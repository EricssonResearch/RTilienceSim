/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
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
#include "statefulqueue.hh"
#include "verbose.hh"
#include "remotestate.hh"

int RemoteState::requestState(sim_time, Packet *)
{
  return 0;
}

int RemoteState::getState(sim_time time, Packet *p, SimObject *e)
{
  Event *state_event;
  unsigned int delay = cached ? get_cache_delay->sample() : get_backend_delay->sample();
  unsigned int pkt_id = p->getPktID();
  unsigned int flow_id = p->getFlowID();
  unsigned int last_miss = 0;
  unsigned int last_evict = 0;

  p->setGetStateTime(time);
  if (cached == 2) {
    if (pkt_id == 0 || !working) {
      if (!warmed || !working) {
        if (verbose_enabled(VerboseModules::state))
          std::cout << "RemoteState::getState pkt_id == 0 and not warmed or not working" << std::endl;
        delay = get_backend_delay->sample();
      }
    } else {
      std::map<unsigned int, unsigned int>::iterator i = misses.find(flow_id);
      
      if (i != misses.end()) {
        last_miss = i->second;
      }

      i = evictions.find(flow_id);
      if (i != evictions.end()) {
        last_evict = i->second;
      }
    
      if (miss_rate > 0 && (pkt_id - last_miss >= miss_rate)) {
        if (verbose_enabled(VerboseModules::state))
          std::cout << "RemoteState::getState Cache miss for " << pkt_id << " missrate: " << miss_rate << std::endl;
        misses[flow_id] = pkt_id;
        delay = get_backend_delay->sample();
      } else if (ttl > 0 && (time - last_evict >= ttl)) {
        if (verbose_enabled(VerboseModules::state))
          std::cout << "RemoteState::getState Evicting time: " << time << " ttl: " << ttl << std::endl;
        delay = get_backend_delay->sample();
        evictions[flow_id] = time;
      }
    }
  } else if (cached == 1) {
    auto search = local.find(flow_id);

    if (search == local.end()) {
      delay = get_backend_delay->sample();
    } else {
      if (search->second == pkt_id - 1) {
        delay = get_cache_delay->sample();
      } else {
        delay = get_backend_delay->sample();
      }
    }
  }
  if (verbose_enabled(VerboseModules::state))
    std::cout << "RemoteState::getState " << time << " " << pkt_id << " delay: " << delay << std::endl;

  state_event = new StateEvent(time + delay, p, 0);
  state_event->setObject(e);
  if (event_list->insert(state_event) < 0) {
    delete state_event;
  }

  return delay;
}

int RemoteState::setState(sim_time time, Packet *p, SimObject *e)
{
  Event *state_event;
  unsigned int pkt_id = p->getPktID();
  unsigned int delay = set_backend_delay->sample();

  p->setSetStateTime(time);
  if (cached == 2) {
    if (write_through)
      delay = set_backend_delay->sample();
    else
      delay = set_cache_delay->sample();
  } else if (cached == 1) {
    unsigned int flow_id = p->getFlowID();
    auto search = local.find(flow_id);

    delay = set_cache_delay->sample();
    if (search == local.end()) {
      local[flow_id] = pkt_id;
    } else {
      if (search->second < pkt_id) {
        search->second = pkt_id;
      } else {
        // abort(); No abort! This can actually happen (for example, in case of fork/join)
      }
    }
  }

  if (verbose_enabled(VerboseModules::state))
    std::cout << "RemoteState::setState: " << pkt_id << " delay: " << delay << std::endl;
  
  if (delay > 0) {
    state_event = new StateEvent(time + delay, p, 0);
    state_event->setObject(e);
    if (event_list->insert(state_event) < 0) {
      delete state_event;
    }
  }
  
  return delay;
}

void RemoteState::setCached(unsigned int val)
{
  cached = val;
}

void RemoteState::setWarmed(bool val)
{
    warmed = val;
}

void RemoteState::setMissRate(unsigned int val)
{
    miss_rate = val;
}

void RemoteState::setReadThrough(bool val)
{
    read_through = val;
}

void RemoteState::setWriteThrough(bool val)
{
    write_through = val;
}

void RemoteState::setGetCacheDelay(RandomVar *val)
{
    delete get_cache_delay;
    get_cache_delay = val;
}

void RemoteState::setGetBackendDelay(RandomVar *val)
{
    delete get_backend_delay;
    get_backend_delay = val;
}

void RemoteState::setSetCacheDelay(RandomVar *val)
{
    delete set_cache_delay;
    set_cache_delay = val;
}

void RemoteState::setSetBackendDelay(RandomVar *val)
{
    delete set_backend_delay;
    set_backend_delay = val;
}

void RemoteState::setTTL(unsigned val)
{
    ttl = val;
}

void RemoteState::fail_status(sim_time time, int status, Packet *p) {
  // Packet is only borrowed during call and may be nullptr!
  (void)time;

  if (!state_fail) {
    return;
  }
  if (status == QUEUE_STATUS_WORKING) {
    working = true;
  } else if (status == QUEUE_STATUS_FAILED) {
    working = false;
    local.clear();

    misses.clear();
    evictions.clear();
  } else if (status == QUEUE_STATUS_TRANSIENT) {
    local.erase(p->getFlowID());
    misses.clear();
    evictions.clear();
  }
}

ClonableObject *RemoteState::clone(ObjectCache *cache)
{
  RemoteState *res = new RemoteState(cache->get_eventlist(), name);

  cache->insert(this, res);

  res->cached    = cached;
  res->warmed    = warmed;
  res->miss_rate = miss_rate;
  res->read_through = read_through;
  res->write_through = write_through;
  delete res->get_cache_delay;
  delete res->get_backend_delay;
  delete res->set_cache_delay;
  delete res->set_backend_delay;
  res->get_cache_delay = CAST(cache->clone(get_cache_delay), RandomVar *);
  res->get_backend_delay = CAST(cache->clone(get_backend_delay), RandomVar *);
  res->set_cache_delay = CAST(cache->clone(set_cache_delay), RandomVar *);
  res->set_backend_delay = CAST(cache->clone(set_backend_delay), RandomVar *);
  res->ttl = ttl;
  res->state_fail = state_fail;
  res->working = working;
  res->misses = misses;
  res->evictions = evictions;
  res->local = local;

  return res;
}
