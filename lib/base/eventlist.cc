/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <climits>
#include <cassert>

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"

EventList::EventList(void)
{
  last_time = LLONG_MAX;
  cache = nullptr;
}

void EventList::run(sim_time time)
{
  last_time = time;

  run_conditionally([this](){return true;});
}

int EventList::insert(QueuableEntity *e)
{
  Event *ev;

  ev = CAST(e, Event *);
  assert(ev->getTime() >= 0);
  if (ev && (ev->getTime() < last_time)) {
    PriorityQueue::insert(e);
//  } else {		FIXME: Cannot invoke "delete" here...
//    delete e;			...insert called from SporadicEvent constructor!!!
    return 0;
  }

  return -1;
}

EventList *EventList::clone(void)
{
  EventList *res;
  Event *ev, *e1;
  ObjectCache *cache;


  ev = CAST(first, Event *);
  if (ev == nullptr) return nullptr;

  res = new EventList();
  res->last_time = last_time;
  cache = new ObjectCache(res);
  res->cache = cache;
  while (ev && ev->next) ev = CAST(ev->next, Event *);
  while (ev) {
    e1 = CAST(cache->clone(ev), Event *);

    res->insert(e1);
    ev = CAST(ev->prev, Event *);
  }

  return res;
}

void EventList::set_last_time(sim_time time)
{
  last_time = time;
}
