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
#include "verbose.hh"
#include "replicatedqueue.hh"
#include "balancedqueues.hh"
#include "statefulqueue.hh"
#include "synchronizedstate.hh"
#include "printstate.hh"

void Committer::arrival(sim_time time, Packet *p)
{
  my_queue.commit(time, p);
}

ClonableObject *Committer::clone(ObjectCache *cache)
{
  StatefulQueue *new_queue = CAST(cache->clone(&my_queue), StatefulQueue *);

  cache->insert(this, &new_queue->out);
  assert(&new_queue->out.my_queue == new_queue);

  return &new_queue->out;
}

void StatefulQueue::arrival(sim_time time, Packet *p)
{
  int res;
  p->setStatefulTime(time, name);
  p->countPassed();
  res = state->requestState(time, p);
  if (res < 0) {
    p->addReason("request state failed");
    p->drop(time);
  } else {
    queue->arrival(time, p);
  }
}

void StatefulQueue::commit(sim_time time, Packet *p)
{
  int res;

  res = state->setState(time, p, this);
  // when res > 0 an Event is already enqueued, when res == 0 we need to call next node
  // while res < 0 indicate a failure to push the state, but that does not impact the current packet currently
  if (res <= 0) {
    p->setEndTime(time); // when forward delay is zero, although Queue set this same time currently.
    next_node->arrival(time, p);
  }
}

void StatefulQueue::action(sim_time time, Event *e)
{
  Packet *p;

  StateEvent *re =  CAST(e, StateEvent *);
  p = re->getPacket();
  p->setEndTime(time);
  next_node->arrival(time, p);
}


void StatefulExecutor::action(sim_time time, Event *e)
{
  // When getState delayed event finish, this function is invoked
  // The Event is a StateEvent and the state is a SynchronizedState
  StateEvent *re =  CAST(e, StateEvent *);
  Packet *p = re->getPacket();

  if (re->getUpdateState()) {
    state->update_pull_state(time, p);
  }

  if (state->can_handle(time, p)) {
      // FIXME print_state("eaction R" + queue->getName(), time, sstate->getStateId(), p->getFlowID(), p->getPktID(), status, check, sstate->is_working());
      p->setExecStartTime(time);  // Overwrite Queue::serve setting of the exec start
      queue->dispatch(time);
  } else {
    // Still lacking the state, abort and drop
    // FIXME print_state("eaction F" + queue->getName(), time, sstate->getStateId(), p->getFlowID(), p->getPktID(), status, check);
    queue->discard(time);
    p->addReason("State not available");
    p->drop(time);
  }
}

ClonableObject *StatefulExecutor::clone(ObjectCache *cache)
{
  StatefulQueue *new_queue = CAST(cache->clone(&my_queue), StatefulQueue *);

  cache->insert(this, &new_queue->my_executor);
  new_queue->my_executor.queue = CAST(cache->clone(queue), Queue *);

  return &new_queue->my_executor;
}

ClonableObject *StatefulQueue::clone(ObjectCache *cache)
{
  StatefulQueue *res = new StatefulQueue(nullptr, cache->get_eventlist(), nullptr);

  cache->insert(this, res);
  res->state     = CAST(cache->clone(state),     State *);
  res->queue     = CAST(cache->clone(queue),     Queue *);
  res->next_node = CAST(cache->clone(next_node), Node_in *);

  return res;
}

ClonableObject *StateEvent::clone(ObjectCache *cache)
{
  StateEvent *res = new StateEvent(time, nullptr, type, priority, update_state);
  ClonableObject *o = DCAST(obj, ClonableObject *);

  cache->insert(this, res);
  res->pkt = CAST(cache->clone(pkt), Packet *);
  res->obj = DCAST(cache->clone(o), SimObject *);

  return res;
}
