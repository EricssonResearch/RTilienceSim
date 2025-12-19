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
#include "packet.hh"
#include "queue.hh"
#include "statefulqueue.hh"
#include "dummystate.hh"

int DummyState::requestState(sim_time, Packet *)
{
  return 0;
}

int DummyState::getState(sim_time time, Packet *p, SimObject *e)
{
  Event *state_event;

  state_event = new StateEvent(time + get_delay, p, 0);
  state_event->setObject(e);
  event_list->insert(state_event);

  return get_delay;
}

int DummyState::setState(sim_time time, Packet *p, SimObject *e)
{
  Event *state_event;

  if (set_delay) {
    state_event = new StateEvent(time + set_delay, p, 1);
    state_event->setObject(e);
    event_list->insert(state_event);
  }

  return set_delay;
}

