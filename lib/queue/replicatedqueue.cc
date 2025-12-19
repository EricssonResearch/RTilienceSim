/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <cstdlib>
#include <cstring>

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

void Collector::arrival(sim_time time, Packet *p)
{
  sim_time last;
  std::map<unsigned int, unsigned long long int>::iterator i = last_pkt.find(p->getFlowID());

  if (i == last_pkt.end()) {
    last = 0;
  } else {
    last = i->second;
  }
  if (p->getPktID() > last) {
    last_pkt[p->getFlowID()] = p->getPktID();
    p->clearResend();
    next_node->arrival(time, p);
  } else {
    delete p;
  }
}

ClonableObject *Collector::clone(ObjectCache *cache)
{
  Collector *res = new Collector(nullptr);

  cache->insert(this, res);
  res->next_node = CAST(cache->clone(next_node), Node_in *);
  res->last_pkt = last_pkt;

  return res;
}

void Collector1::arrival(sim_time time, Packet *p)
{
  std::map<unsigned int, std::set<unsigned long long int>>::iterator i = missing.find(p->getFlowID());
  if (i != missing.end() && i->second.find(p->getPktID()) != i->second.end()) {
    unsigned int id = p->getPktID();

    p->clearResend();
    next_node->arrival(time, p);
    i->second.erase(id);
  } else {
    p->setDedupTime(time);
    delete p;
  }
}

ClonableObject *Collector1::clone(ObjectCache *cache)
{
  Collector1 *res = new Collector1(nullptr, gc_tout, max_set_size);

  cache->insert(this, res);
  res->next_node = CAST(cache->clone(next_node), Node_in *);
  //res->last_pkt = last_pkt; FIXME: not needed???
  res->missing  = missing;

  return res;
}

void Collector2::arrival(sim_time time, Packet *p)
{
  unsigned int i;

  for (i = 0; i < ring_size; i++) {
    if (received[i] == std::pair<int, unsigned long long int>(p->getFlowID(), p->getPktID())) {
      delete p;

      return;
    }
  }

  received[ring_position] = std::pair<int, unsigned long long int>(p->getFlowID(), p->getPktID());
  ring_position = (ring_position + 1) % ring_size;
  p->clearResend();
  next_node->arrival(time, p);
}

ClonableObject *Collector2::clone(ObjectCache *cache)
{
  Collector2 *res = new Collector2(nullptr, ring_size);

  cache->insert(this, res);
  res->next_node = CAST(cache->clone(next_node), Node_in *);
  //res->last_pkt = last_pkt; FIXME: not needed???
  //res->missing  = missing;  FIXME: not needed???
  res->ring_position = ring_position;
  res->received      = received;

  return res;
}


void ReplicatedQueue::arrival(sim_time t, Packet *p)
{
  RetransmitEvent *re = nullptr;

  collector.waitFor(p->getFlowID(), p->getPktID());
  switch (type) {
    case Resend::critical:
      q2.arrival(t, new Packet(p));
      break;
    case Resend::deadline:
      assert_nx(tout, 0);
      re = new RetransmitEvent(t - p->response_time(t) + tout, new Packet(p));
      re->setObject(this);
      eventlist->insert(re);
      break;
    case Resend::timeout:
      assert_nx(tout, 0);
      re = new RetransmitEvent(t + tout, new Packet(p));
      re->setObject(this);
      eventlist->insert(re);
      break;
    case Resend::dynamic:
      abort();
    case Resend::none:
      break;
  }
  q1.arrival(t, p);
}

void ReplicatedQueue::action(sim_time time, Event *e)
{
  Packet *p;

  RetransmitEvent *re =  CAST(e, RetransmitEvent *);
  p = re->getPacket();
  if (collector.isMissing(p->getFlowID(), p->getPktID())) {
    q2.arrival(time, p);
  } else {
    delete p;
  }
}

ClonableObject *ReplicatedQueue::clone(ObjectCache *)
{
  abort();
}
