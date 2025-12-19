/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"
#include "randomvar.hh"
#include "sporadicevent.hh"

SporadicEvent::SporadicEvent(sim_time o, RandomVar *t, EventList *l) : Event(o)
{
  ia = t;
  list = l;
  if (t) list->insert(this);
}

int SporadicEvent::doit(void)
{
  Event::doit();
  time += ia->sample();
  list->insert(this);

  return 0;
}

ClonableObject *SporadicEvent::clone(ObjectCache *cache)
{
  SporadicEvent *res = new SporadicEvent(time, nullptr, cache->get_eventlist());
  ClonableObject *o = DCAST(obj, ClonableObject *);

  cache->insert(this, res);
  res->ia = CAST(cache->clone(ia), RandomVar *);
  res->obj = DCAST(cache->clone(o), SimObject *);

  return res;
}
