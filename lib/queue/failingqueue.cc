/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <cstdlib>
#include <cstring>

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"
#include "randomvar.hh"
#include "filevar.hh"
#include "sporadicevent.hh"
#include "packet.hh"
#include "queue.hh"
#include "failingqueue.hh"

ClonableObject *FailingQueue::clone(ObjectCache *cache)
{
    PriorityQueue tq;
    QueuableEntity *p;
    RandomVar *new_c =  CAST(cache->clone(exec), RandomVar *);
    FileVar *new_recovery =  CAST(cache->clone(recovery), FileVar *);
    Packet *curr =      CAST(q.popFirst(), Packet *);
    FailingQueue *res = new FailingQueue(new_c, cache->get_eventlist(), nullptr, 0, 0, new_recovery, max_size, resend_max_size);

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
    res->executor->setQueue(res);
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

    res->failure = CAST(cache->clone(failure), FileVar *);
    delete res->fail_before_rnd;
    res->fail_before_rnd = CAST(cache->clone(fail_before_rnd), FileVar *);
    delete res->fail_after_rnd;
    res->fail_after_rnd = CAST(cache->clone(fail_after_rnd), FileVar *);
    res->fail_event = CAST(cache->clone(fail_event), Event *);
    res->recover_event = CAST(cache->clone(recover_event), Event *);
    res->working = working;

    return res;
}
