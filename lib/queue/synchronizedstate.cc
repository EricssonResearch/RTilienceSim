/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <climits>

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
#include "balancedqueues.hh"
#include "verbose.hh"
#include "statefulqueue.hh"
#include "synchronizedstate.hh"
#include "printstate.hh"

unsigned int SynchronizedState::id;

int StateSyncDist::pull(sim_time time, Packet *p, unsigned int puller, int from)
{
  (void) puller;
  if (from == -1) {
    // We do a pull from all that are not this instance
    // This can't fail directly due to that we don't assume direct failure like no network.
    // We don't use the below loop for this model since we always get get_delay (at least one have the latest, which we know after that delay).

    // int delay = 0;
    // for (auto n = instances.begin(); n != instances.end(); n++) {
    //   if (n->first != puller) {
    //     auto status = n->second.get().read(time, p);
    //     if (status == 0) {
    //       // At least one of them have latest
    //       delay = (delay < get_delay)? get_delay : delay;
    //     }
    //   }
    // }
    return get_delay->sample();
  } else {
    if (instances.find(from) != instances.end()) {
      if (instances.find(from)->second.get().read(time, p) == 0) {
        return get_delay->sample();
      }
    }
  }
  // This will not happen with current model
  std::cout << "pull -1" << std::endl;
  return -1;
}

void StateSyncDist::future_write(sim_time time, Packet *p, SynchronizedState *state)
{
  StateEvent *write_event;
  Packet *p1 = new PacketCopy(p);
  sim_time local_set_time = time + local_set_delay->sample();

  write_event = new StateEvent(local_set_time, p1, 2, 10);
  write_event->setObject(state);
  if (event_list->insert(write_event) < 0) {
    delete write_event;
  }
  state->set_future_write(local_set_time, p->getFlowID(), p->getPktID());
}

int StateSyncDist::push(sim_time time, Packet *p, unsigned int from, int to)
{
  StateEvent *write_event;
  sim_time remote_set = remote_set_delay->sample();
  sim_time forward;

  if (forward_delay != nullptr) {
    forward = forward_delay->sample();
  } else {
    forward = remote_set;
  }

  if (to == -1) {
    for (auto n = instances.begin(); n != instances.end(); n++) {

      if (n->first != from) {
        Packet *p1 = new PacketCopy(p);

	print_state("push", time, n->first, p->getFlowID(), p->getPktID(), from, n->second.get().getStateId(), remote_set);
        write_event = new StateEvent(time + remote_set, p1, 2, 10);  // Write have higher priority (low nbr) then reads
        write_event->setObject(&n->second.get());
        if (event_list->insert(write_event) < 0) {
          delete write_event;
	}
        n->second.get().set_future_write(time + remote_set, p->getFlowID(), p->getPktID());
      }
    }
  } else {
    auto n = instances.find(to);
    if (n != instances.end()) {
      Packet *p1 = new PacketCopy(p);

      write_event = new StateEvent(time + remote_set, p1, 2, 10);  // Write have higher priority (low nbr) then reads
      write_event->setObject(&n->second.get());
      if (event_list->insert(write_event) < 0) {
        delete write_event;
      }
      n->second.get().set_future_write(time + remote_set, p->getFlowID(), p->getPktID());
    } else {
      // No such instance
      return -1;
    }
  }

  return forward;
}


ClonableObject *StateSyncDist::clone(ObjectCache *cache)
{
  RandomVar *get = CAST(cache->clone(get_delay), RandomVar *);
  RandomVar *remote_set = CAST(cache->clone(remote_set_delay), RandomVar *);
  RandomVar *local_set = CAST(cache->clone(local_set_delay), RandomVar *);
  RandomVar *forward = forward_delay ? CAST(cache->clone(forward_delay), RandomVar *) : nullptr;
  StateSyncDist *res = new StateSyncDist(cache->get_eventlist(), get, remote_set, local_set, forward);

  cache->insert(this, res);
  res->flow_last_pkt_id = flow_last_pkt_id;
  // set res->instances...
  for (auto i : instances) {
    SynchronizedState *new_s = CAST(cache->clone(&i.second.get()), SynchronizedState *);

    //res->instances[i.first] = std::reference_wrapper<SynchronizedState>(*g);
    res->instances.insert(std::pair<unsigned int,std::reference_wrapper<SynchronizedState>>(i.first, *new_s));
  }

  return res;
}

int SynchronizedState::requestState(sim_time, Packet *)
{
  return 0;		// FIXME: This could start doing a statesync.pull???
}

int SynchronizedState::read(sim_time time, Packet *p)
{
  if (working == false) {
    // We are not working, so we say we are behind
    return INT_MAX;
  }
  unsigned int flow_id = p->getFlowID();
  unsigned int pkt_id = p->getPktID();
  if (pkt_id == 0 || statesync->get_last_seen_packet(p) == 0) {
    // None have previous state since initial, so we say we have it
    return 0;
  }

  unsigned int last_pkt_id = statesync->get_last_seen_packet(p);
  auto search = local.find(flow_id);

  if (search == local.end()) {
    // The flow state does not exist on this instance
    print_state("read F", time, state_id, flow_id, pkt_id, -1, last_pkt_id, local.size());
    return 1;
  } else {
    print_state("read R", time, state_id, flow_id, pkt_id, search->second, last_pkt_id, local.size());
    /* pos: instance state is behind              */
    /* eql: instance state is up to date          */
    /* neg: instance state is ahead (impossible)  */
    return last_pkt_id - search->second;
  }
}

void SynchronizedState::write(sim_time time, Packet *p)
{
  unsigned int flow_id = p->getFlowID();
  unsigned int pkt_id = p->getPktID();

  if (working == false) {
    // Don't update state if we are not working, instead update local unavailable
    auto search = local_unavailable.find(flow_id);
    if (search == local_unavailable.end()) {
      local_unavailable[flow_id] = pkt_id;
    } else {
      if (search->second < pkt_id) {
        search->second = pkt_id;
      }
    }
    return;
  }
  auto search = local.find(flow_id);

  if (search == local.end()) {
    local[flow_id] = pkt_id;
    print_state("write N", time, state_id, flow_id, pkt_id, local.size());
  } else {
    if (search->second < pkt_id) {
      search->second = pkt_id;
      print_state("write U", time, state_id, flow_id, pkt_id, search->second, local.size());
    } else {
      print_state("write F", time, state_id, flow_id, pkt_id, search->second, local.size());
    }
  }
  statesync->set_last_seen_packet(p);
}

void SynchronizedState::write(unsigned int flow_id, unsigned int pkt_id)
{
  // Update state without without checks, used for state recovery
  auto search = local.find(flow_id);
  if (search == local.end()) {
    local[flow_id] = pkt_id;
  } else {
    if (search->second < pkt_id) {
      search->second = pkt_id;
    }
  }
}

int SynchronizedState::state_check(sim_time time, Packet *p)
{
  (void) time;
  unsigned int flow_id = p->getFlowID();
  unsigned int pkt_id = p->getPktID();
  auto search = local.find(flow_id);

  if (search == local.end()) {
    return INT_MAX;
  } else {
    return search->second - pkt_id;
  }
}

int SynchronizedState::state_unavailable(sim_time time, Packet *p)
{
  (void) time;
  unsigned int flow_id = p->getFlowID();
  unsigned int pkt_id = p->getPktID();
  auto search = local_unavailable.find(flow_id);

  if (search == local_unavailable.end()) {
    return INT_MAX;
  } else {
    return search->second - pkt_id;
  }
}

int SynchronizedState::getState(sim_time time, Packet *p, SimObject *e)
{
  int delay;
  auto last_pkt_id = statesync->get_last_seen_packet(p);
  StateEvent *get_event;
  auto n = future_writes.find(p->getFlowID());
  bool update_state = false;

  p->setGetStateTime(time);
  print_state("getState", time, state_id, p->getFlowID(), p->getPktID(), last_pkt_id);

  /* The first packet is special: always assume to have the state! */
  if (p->getPktID() == 0) {
    delay = 0;
  } else {
    auto local_search = local.find(p->getFlowID());

    /* No local state: pull, unless there is no state around */
    if (local_search == local.end()) {
      if (last_pkt_id == 0) {
        delay = 0;
      } else {
        delay = statesync->pull(time, p, state_id, -1);
      }
    } else {
      if (local_search->second > last_pkt_id) {
        abort();	// IMPOSSIBLE
      }

      /* The local state is too old: pull if the updated state is around, otherwise drop */
      if (local_search->second + 1 < p->getPktID()) {
        if (last_pkt_id + 1 == p->getPktID() || last_pkt_id == p->getPktID()) {
          delay = statesync->pull(time, p, state_id, -1);
	} else {
          if (n != future_writes.end() && n->second.second + 1 == p->getPktID()) {
            delay = n->second.first - time;
          } else {
            delay = -1;
          }
	} 
      } else if (local_search->second + 1 == p->getPktID() || local_search->second == p->getPktID()) {
        /* We have an OK local state */
        delay = 0;
      } else {
        /* The local state is in the future: we already discarded the state needed to process this packet, and there is no way to recover it */
	delay = -1;
      }
    }
  }

  if (delay < 0) {
    return -1;
  }

  if (n != future_writes.end()) {
    /* There is a pending write which will provide the needed state */
    if (n->second.second + 1 == p->getPktID() || n->second.second == last_pkt_id) {
      if (n->second.first >= time && n->second.first <= time + delay) {
        /* The state will arrive before the delay */
        delay = n->second.first - time;
      } else if (delay > 0) {
        /* The state will arrive after delay, so the read event has to update it */
        update_state = true;
      }
    }
  } else if (delay > 0) {
    update_state = true;
  }

  // Set prio to 5, since we want to execute after all possible state updates at that time (default prio 50)
  get_event = new StateEvent(time + delay, p, 0, 5, update_state);
  get_event->setObject(e);
  if (event_list->insert(get_event) < 0) {
    delete get_event;
  }

  return delay;
}

int SynchronizedState::setState(sim_time time, Packet *p, SimObject *e)
{
  unsigned int delay;
  p->setSetStateTime(time);
  // assert(set_event == nullptr); // Why would this be null, we don't have anything that set it to null???
  statesync->future_write(time, p, this);
  statesync->set_last_seen_packet(p);

  print_state("setState", time, state_id, p->getFlowID(), p->getPktID(), statesync->get_last_seen_packet(p));
  // We do not know who to push to, just broadcast a push to everyone (-1)
  delay = statesync->push(time, p, state_id, -1);

  // We work synchronosly so wait until we have an ack (simulated by just waiting set_event duration)
  if (delay > 0) {
    StateEvent *set_event;

    set_event = new StateEvent(time + delay, p, 1);
    set_event->setObject(e);
    if (event_list->insert(set_event) < 0) {
      delete set_event;
    }
  }

  return delay;
}

void SynchronizedState::fail_status(sim_time time, int status, Packet *p) {
  // Packet is only borrowed during call and may be nullptr!
  if (!state_fail) {
    return;
  }
  if (status == QUEUE_STATUS_WORKING) {
    working = true;
    // Pull from everyone, simulated as populating local after get_delay
    warm_state_event = new StateEvent(time + statesync->pull(time, p, 0, -1), nullptr, 0, 10);
    warm_state_event->setObject(this);
    if (event_list->insert(warm_state_event) < 0) {
      delete warm_state_event;
      warm_state_event = nullptr;
    }
  } else if (status == QUEUE_STATUS_FAILED) {
    working = false;
    // empty local state
    local.clear();
    if (warm_state_event != nullptr) {
      event_list->remove(warm_state_event);
      delete warm_state_event;
      warm_state_event = nullptr;
    }
  } else if (status == QUEUE_STATUS_TRANSIENT && p != nullptr) {
    // remove the packets flow id from the local state if it exist
    local.erase(p->getFlowID());
    // Pull from everyone, simulated as populating local after get_delay
    if (warm_state_event != nullptr) {
      event_list->remove(warm_state_event);
    }
    warm_state_event = new StateEvent(time + statesync->pull(time, p, 0, -1), nullptr, 0, 10);
    warm_state_event->setObject(this);
    if (event_list->insert(warm_state_event) < 0) {
      delete warm_state_event;
      warm_state_event = nullptr;
    }
  }
  // std::cout << time << ": " << "State " << state_id << " failed with status " << status << " and packet " << (p == nullptr ? 0 : p->getFlowID()) << ":" << (p == nullptr ? 0 : p->getPktID()) << std::endl;
}

void StateSync::warm_state(SynchronizedState *state) {
  // Set local state equal to last seen state across all distributed states
  for (auto flow_id = flow_last_pkt_id.begin(); flow_id != flow_last_pkt_id.end(); flow_id++) {
    state->write(flow_id->first, flow_id->second /*last seen packet id*/);
  }
}

void SynchronizedState::action(sim_time time, Event *e) {
  // Warm state event action after a recovery from a fail of the instance state
  // Simulates a pull and the delayed write of the local state
  (void) time;
  StateEvent *re =  CAST(e, StateEvent *);
  if (re == warm_state_event) {
    // if (verbose_enabled(VerboseModules::drop)) std::cout << name << " " << time << " statefail++ " << working  << std::endl;
    warm_state_event = nullptr;
    if (working) {
      statesync->warm_state(this);
    }
  } else if (re->getWhy() == 2) {
    Packet *p = re->getPacket();
    write(time, p);
    delete p;
  } else {
    std::cerr << "strange event type " << re->getWhy() << std::endl;
    abort();
  }
}

ClonableObject *SynchronizedState::clone(ObjectCache *cache)
{
  SynchronizedState *res = new SynchronizedState(cache->get_eventlist(), nullptr, name);

  cache->insert(this, res);

  res->id = id;
  res->state_id = state_id;
  res->local = local;
  res->local_unavailable = local_unavailable;
  res->future_writes = future_writes;
  res->working = working;
  res->state_fail = state_fail;

  res->statesync = CAST(cache->clone(statesync), StateSync *);

  res->warm_state_event = CAST(cache->clone(warm_state_event), StateEvent *);

  return res;
}
