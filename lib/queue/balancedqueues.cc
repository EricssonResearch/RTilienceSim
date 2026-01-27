/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <cstdint>

#include "sim_assert.hh"

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"
#include "randomvar.hh"
#include "sporadicevent.hh"
#include "packet.hh"
#include "queue.hh"
#include "replicatedqueue.hh"
#include "flows.hh"
#include "verbose.hh"
#include "balancedqueues.hh"

Queue* BalancedQueue::getAndUpdateQueue(Packet *p) {
  /*** ROUND ROBIN LB ***/
  if (balance_type == BalanceType::rr) {
    Queue *q = & queues.at(current_queue).get();
    current_queue = (current_queue + 1) % queues.size();
    return q;
  }
  /*** STICKY LB ***/
  if (balance_type == BalanceType::sticky || balance_type == BalanceType::semisticky) {
    // Search for (flowId, resend count)
    std::tuple<unsigned int, unsigned int> flow_resend = std::make_tuple(p->getFlowID(), p->getResend());
    std::map<std::tuple<unsigned int, unsigned int>, unsigned int>::iterator i = sticky.find(flow_resend);
    std::map<std::tuple<unsigned int, unsigned int>, unsigned int>::iterator j;
    if (i == sticky.end()) {
      // New flow, pick a queue that not already used by flow with least work
      j = sticky.find(std::make_tuple(p->getFlowID(), p->getResend() == 0 ? 1 : 0));
      unsigned long min_queue = queues.size()+100;
      unsigned long min = INT32_MAX;
      for (unsigned long t=0; t<queues.size(); t++) {
        bool other = (j != sticky.end() && j->second  != t) || j == sticky.end() ? true : false;  // is queue not used by others in flow
        if (other && queues.at(t).get().is_working() && metas.at(t).get().get(p->getResend()) < min) {
          min_queue = t;
          min = metas.at(t).get().get(p->getResend());
        }
      }
      if (min == INT32_MAX) {
        // No working queue found, pick any but not the same as for other in this flow
        min_queue = ((j != sticky.end() ? j->second : 0) + 1) % queues.size();
      }
      Queue *q = & queues.at(min_queue).get();
      metas.at(min_queue).get().inc(p->getResend());
      sticky[flow_resend] = min_queue;
      if (verbose_enabled(VerboseModules::balance)) std::cout << name << "stick Flow: " << p->getFlowID() << " resends: " << p->getResend() << " Q: " << min_queue << std::endl;
      // current_queue = (current_queue + 1) % queues.size();
      return q;
    } else {
      // Get existing sticky queue
      Queue *q = & queues.at(i->second).get();
      // If queue is not working, for semisticky pick a new one
      if (balance_type == BalanceType::semisticky && !q->is_working()) {
        // Make sure to pick a new queue, not used by this flow and working, but stay if that is not possible
        j = sticky.find(std::make_tuple(p->getFlowID(), p->getResend() == 0 ? 1 : 0));
        unsigned long min_queue = queues.size()+100;
        unsigned long min = INT32_MAX;
        for (unsigned long t=0; t<queues.size(); t++) {
          bool other = (j != sticky.end() && j->second  != t) || j == sticky.end() ? true : false;  // is queue not used by others in flow
          if (other && queues.at(t).get().is_working() && metas.at(t).get().get(p->getResend()) < min) {
            min_queue = t;
            min = metas.at(t).get().get(p->getResend());
          }
        }
        p->addReason("sticky migrate: " + std::to_string(i->second) + " -> " + std::to_string(min_queue));
        // For debugging print sticky distribution ---
        // for (unsigned long t=0; t<queues.size(); t++) {
        //   p->addReason(std::to_string(t) + "(" + (queues.at(t).get().is_working() ? "O" : "X") + "):" + 
        //     std::to_string(metas.at(t).get().get(0)) + "," + std::to_string(metas.at(t).get().get(1)));
        // }
        // --- end debugging
        if (min < INT32_MAX) {
          // Found a working queue
          metas.at(min_queue).get().inc(p->getResend());
          metas.at(i->second).get().dec(p->getResend());
          i->second = min_queue;
          q = & queues.at(min_queue).get();
        }
      }
      return q;
    }
  }
  assert(false);

  return nullptr;		// Just to make the compiler happier
}

Queue* BalancedQueue::getQueue(Packet *p) {
  /*** ROUND ROBIN LB ***/
  if (balance_type == BalanceType::rr) {
    Queue *q = & queues.at(current_queue).get();
    return q;
  }
  /*** STICKY LB ***/
  if (balance_type == BalanceType::sticky) {
    // Search for (flowId, resend count)
    std::tuple<unsigned int, unsigned int> flow_resend = std::make_tuple(p->getFlowID(), p->getResend());
    std::map<std::tuple<unsigned int, unsigned int>, unsigned int>::iterator i = sticky.find(flow_resend);
    if (i == sticky.end()) {
      // No stickyness yet pick any
      Queue *q = & queues.at(current_queue).get();
      return q;
    } else {
      // Get existing sticky queue
      Queue *q = & queues.at(i->second).get();
      return q;
    }
  }
  assert(false);

  return nullptr;		// Just to make the compiler happier
}

void BalancedQueue::arrival(sim_time t, Packet *p)
{
  RetransmitEvent *re = nullptr;
  Queue* q;
  assert(queues.size() > 0);
  if (verbose_enabled(VerboseModules::balance)) std::cout << name << "  send Flow: " << p->getFlowID() << " Packet: " << p->getPktID() << " resends: " << p->getResend() << std::endl;
  collector.waitFor(p->getFlowID(), p->getPktID());
  p->countRouted();
  p->setArrivalTime(t, name);
  p->clearResend(); // Now we can reset resend count for next queue
  switch (type) {
    case Resend::critical:
      Packet* p2;
      q = getAndUpdateQueue(p);
      p2 = new Packet(p); // TimeTrack trace info is reset at copy
      q->arrival(t, p);
      p2->setArrivalTime(t, name);
      p2->incResend();
      q = getAndUpdateQueue(p2);
      p2->countResends();
      p2->countRouted();
      q->arrival(t, p2);
      break;
    case Resend::deadline:
      assert_nx(tout, 0);
      re = new RetransmitEvent(t - p->response_time(t) + tout, new Packet(p));
      re->setObject(this);
      if (eventlist->insert(re) < 0) {
        delete re;
      }
      q = getAndUpdateQueue(p);
      q->arrival(t, p);
      break;
    case Resend::timeout:
      //assert(tout);
      re = new RetransmitEvent(t + tout, new Packet(p));
      re->setObject(this);
      if (eventlist->insert(re) < 0) {
        delete re;
      }
      q = getAndUpdateQueue(p);
      q->arrival(t, p);
      break;
    case Resend::dynamic: {
      // FIXME: this code use current_queue directly (so does not play well with sticky), also it miss an explicit drop if timeleft is 0 or less, etc
      int timeleft = (FLOW::deadline_get(p->getFlowID())) - (p->response_time(t));             
      if (timeleft > 0) {
        double earliness = double(timeleft) / double(critical_path);
        double active =  double(queues.at(current_queue).get().getActive(0)) / double(t);
        double percentile = (2661*pow(active,4)-3771*pow(active,3)+1822*pow(active,2)-250*active+29)*earliness;        
        Packet* p2 = new Packet(p);
        //std::cout << "\n active: "<< active<<" earliness : "<< earliness<<" percentile : "<< percentile;    
        percentile = (100 < percentile) ? 1 : percentile/100.0;
        //std::cout << " percentile 2: "<< percentile;  
        q = getQueue(p2);
        tout = q->percentile(percentile) + 1;
        re = new RetransmitEvent(t + tout, p2);
        re->setObject(this);
        if (eventlist->insert(re) < 0) {
          delete re;
        }
        q = getAndUpdateQueue(p);
        q->arrival(t, p);
      }
      break;
    }
    case Resend::none:
        q = getAndUpdateQueue(p);
        q->arrival(t, p);
      break;
  }
  
}

void BalancedQueue::action(sim_time time, Event *e)
{
  Packet *p;
  unsigned int resend=0;
  Queue * q;

  RetransmitEvent *re =  CAST(e, RetransmitEvent *);
  p = re->getPacket();
  if (!slotted) {
    assert(e->getPriority() != 66);
    if (collector.isMissing(p->getFlowID(), p->getPktID())) {
      resend = p->incResend();
      if (verbose_enabled(VerboseModules::balance)) std::cout << name << "resend Flow: " << p->getFlowID() << " Packet: " << p->getPktID() << " resends: " << resend << std::endl;
      p->setArrivalTime(time, name);
      q = getAndUpdateQueue(p);
      p->countResends();
      p->countRouted();
      q->arrival(time, p);
    } else {
      delete p;
    }
  } else {
    if (e->getPriority() == 66) {
      resend = p->incResend();
      if (verbose_enabled(VerboseModules::balance)) std::cout << name << "resend Flow: " << p->getFlowID() << " Packet: " << p->getPktID() << " resends: " << resend << std::endl;
      p->setArrivalTime(time, name);
      q = getAndUpdateQueue(p);
      p->countResends();
      p->countRouted();
      q->arrival(time, p);
    } else {
      if (collector.isMissing(p->getFlowID(), p->getPktID())) {
        Event *re1;

        re1 = new RetransmitEvent(time + 1, p, 66);
        re1->setObject(this);
        if (eventlist->insert(re1) < 0) {
          delete re1;
        }
      } else {
        delete p;
      }
    }
  }
}

ClonableObject *BalancedQueue::clone(ObjectCache *cache)
{
  Collector *new_collector = CAST(cache->clone(&collector), Collector *);
  Node_in *new_next = CAST(cache->clone(next_node), Node_in *);
  BalancedQueue *res = new BalancedQueue(*new_collector, cache->get_eventlist(), new_next, type, tout, slotted, balance_type);

  cache->insert(this, res);
  res->name          = name;

  //TODO: initialize queues;
  for (auto q : queues) {
    res->queues.push_back(*CAST(cache->clone(&(q.get())), Queue *));
  }
  //TODO: initialize metas;
  for (auto m : metas) {
    BalancedQueueMeta *new_meta = new BalancedQueueMeta(m.get().get(0), m.get().get(1));

    res->metas.push_back(*new_meta);
  }
  res->current_queue = current_queue;
  res->sticky = sticky;
  res->exec_rate = exec_rate;

  return res;
}
