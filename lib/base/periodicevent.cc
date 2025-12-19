/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"
#include "periodicevent.hh"

PeriodicEvent::PeriodicEvent(sim_time o, sim_time p, EventList *l) : Event(o)
{
  period = p;
  list = l;
  list->insert(this);
}

int PeriodicEvent::doit(void)
{
  Event::doit();
  time += period;
  list->insert(this);

  return 0;
}
