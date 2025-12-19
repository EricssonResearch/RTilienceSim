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
#include "diststate.hh"

int DistributedState::requestState(sim_time, Packet *)
{
  return 0;
}

int DistributedState::getState(sim_time time, Packet *p, SimObject *e)
{
  Event *state_event;
  int delay;
  auto search = local.find(p->getFlowID());

  // Is local up to date?
  if (search != local.end() && search->second == (p->getPktID() - 1)) {
    delay = 0;
  } else {
    delay = get_delay;
  }

  state_event = new StateEvent(time + delay, p, 0);
  state_event->setObject(e);
  event_list->insert(state_event);

  return delay;
}

int DistributedState::setState(sim_time time, Packet *p, SimObject *e)
{
  Event *state_event;
  auto search = local.find(p->getFlowID());
  if (search == local.end()) {
    local[p->getFlowID()] = p->getPktID();
  } else {
    search->second = p->getPktID();
  }

  if (set_delay) {
    state_event = new StateEvent(time + set_delay, p, 1);
    state_event->setObject(e);
    event_list->insert(state_event);
  }

  return set_delay;
}

