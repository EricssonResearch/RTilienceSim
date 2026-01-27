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
//#include "statobject.hh"
//#include "stat.hh"
//#include "waitobject.hh"
//#include "waitstat.hh"
//#include "avgobject.hh"
#include "packet.hh"
#include "verbose.hh"
#include "queue.hh"

void DedicatedCore::wakeup(sim_time time, Packet *)
{
  queue->dispatch(time);
}

void DedicatedCore::sleep(sim_time time)
{
  queue->preempt(time);
}

ClonableObject *DedicatedCore::clone(ObjectCache *cache)
{
  Queue *new_queue = CAST(cache->clone(queue), Queue *);

  cache->insert(this, &new_queue->dedicated_core);

  return &new_queue->dedicated_core;
}

void Queue::serve(sim_time t)
{
  assert_x(remaining_et, 0);
  assert(end == nullptr);
  assert_x(block_time, 0);
  block_time = t;
  served->setExecStartTime(t);  // When stateful will be overwritten by the StatefulExecutor::action
  remaining_et = exec->sample();
  if (!preempted) executor->wakeup(t, served);
}

void Queue::discard(sim_time t)
{
  assert_x(start_time, 0);
  assert(end == nullptr);
  assert(served != nullptr);
  blocking_time += t - block_time;
  block_time = 0;
  remaining_et = 0;
  // NB! caller delete the currently served packet when returning,
  // e.g. by calling drop() based on their own packet pointer.
  served = CAST(q.popFirst(), Packet *);
  if (served) {
    size--;
    if (served->getResend() > 0) {
      resend_size--;
    }
    serve(t);
  } else {
    assert(size == 0);
  }
}

void Queue::dispatch(sim_time t)
{
  end = new Event(t + remaining_et);
  end->setObject(this);
  eventlist->insert(end);
  assert_x(start_time, 0);
  start_time = t;
  blocking_time += t - block_time;
  block_time = 0;
  preempted = false;
}

void Queue::preempt(sim_time t)
{
  assert_x(block_time, 0);
  assert_ge_x(remaining_et, t - start_time);
  remaining_et -= (t - start_time);
  start_time = 0;
  if (end) {
    eventlist->remove(end);
    delete end;
    end = nullptr;
    block_time = t;
  }
  if (served) preempted = true;
}

void Queue::arrival(sim_time t, Packet *p)
{
  p->setSubname(name);
  p->setQueueTime(t);
  if (served) {
    if ((p->getResend() == 0 && max_size && size == max_size) || (p->getResend() == 1 && resend_max_size && size >= resend_max_size)) {
      if (verbose_enabled(VerboseModules::drop)) std::cout << name << "drop qarr  " << p->getFlowID() << " " << p->getPktID() << std::endl;
      p->addReason("queue full " + std::to_string(p->getResend()) + " " + std::to_string(size) + "=" + std::to_string(max_size) + "|" + std::to_string(resend_max_size));
      p->drop(t);
      return;
    }
    size++;
    if (p->getResend() > 0) {
      resend_size++;
    }
    q.insert(p);
  } else {
    assert(end == nullptr);
    served = p;
    serve(t);
  }
}

void Queue::action(sim_time time, Event *e)
{
  if (e == end) {
    Packet *old;

    assert(preempted == false);
    assert_x(block_time, 0);
    assert(served);
    active_time += time - start_time;
    served->setExecStopTime(time);
    served->setEndTime(time);  // Might be overwritten by StatefulQueue if used
    old = served;
    served = CAST(q.popFirst(), Packet *);
    end = nullptr;
    if (served == nullptr) {
      assert(size == 0);
      executor->sleep(time);
    }
    next_node->arrival(time, old);
    if (served) {
      if (!preempted) {
        remaining_et -= time - start_time;
        start_time = 0;
      }
      size--;
      if (served->getResend() > 0) {
        resend_size--;
      }
      serve(time);
    }
  } else {
    abort();
  }
}

ClonableObject *Queue::clone(ObjectCache *cache)
{
    PriorityQueue tq;
    QueuableEntity *p;
    RandomVar *new_c =  CAST(cache->clone(exec), RandomVar *);
    Packet *curr =      CAST(q.popFirst(), Packet *);
    Queue *res = new Queue(new_c, cache->get_eventlist(), nullptr, max_size);

    cache->insert(this, res);
    res->next_node = CAST(cache->clone(next_node), Node_in *);
    res->remaining_et  = remaining_et;
    res->active_time   = active_time;
    res->blocking_time = blocking_time;
    res->fail_time     = fail_time;
    res->start_time    = start_time;
    res->block_time    = block_time;
    res->end           = CAST(cache->clone(end), Event *);
    res->served        = CAST(cache->clone(served), Packet *);
    res->size          = size;
    res->resend_size   = resend_size;
    res->critical_path = critical_path;
    res->name          = name;
    res->executor      = CAST(cache->clone(executor), Executor *);
    res->exec_rate     = exec_rate;

    // initialize res->q... TODO: simplify?
    while (curr != nullptr) {
      Packet *new_pkt = CAST(cache->clone(curr), Packet *);
      res->q.insert(new_pkt);
      tq.insert(curr);
      curr = CAST(q.popFirst(), Packet *);
    }

    p = tq.popFirst();
    while (p != nullptr) {
      q.insert(p);
      p = tq.popFirst();
    }

    return res;
}

