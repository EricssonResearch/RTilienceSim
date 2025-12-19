/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <cstdlib>

#include "simobject.hh"
#include "queuableentity.hh"
#include "clonableobject.hh"
#include "packet.hh"
#include "priorityqueue.hh"
#include "event.hh"
#include "eventlist.hh"
#include "randomvar.hh"
#include "sporadicevent.hh"
#include "packetqueue.hh"
#include "queue.hh"

#include "join.hh"

bool Join::internal_arrival(JoinIn *in, sim_time time, Packet *p)
{
  unsigned int i;
  bool arrived = true;

  for (i = 0; i < size; i++) {
    if ((in != inputs[i]) && !inputs[i]->has(p)) {
      arrived = false;
    }
  }
  if (arrived) {
    for (i = 0; i < size; i++) {
      if (in != inputs[i]) {
        p->setJoinTime(time);
        inputs[i]->clean(p);
      }
    }
    next_node->arrival(time, p);
  }

  return arrived;
}

ClonableObject *Join::clone(ObjectCache *cache)
{
  Join *res;
  unsigned int i;

  res = new Join(nullptr, size);
  cache->insert(this, res);
  for (i = 0; i < size; i++) {
    delete res->inputs[i];
    res->inputs[i] = CAST(cache->clone(inputs[i]), JoinIn *);
  }
  res->cnt = cnt;
  res->next_node = CAST(cache->clone(next_node), Node_in *);

  return res;
}

void JoinIn::arrival(sim_time time, Packet *p)
{
  if (time - prev_gc_time > gc_period) {
    my_queue.do_gc(time);
    prev_gc_time = time;
  }
  if (!my_join->internal_arrival(this, time, p)) {
    my_queue.insert(p);
  }
}

ClonableObject *JoinIn::clone(ObjectCache *cache)
{
  JoinIn *res = new JoinIn(gc_period);
  Packet *curr = CAST(my_queue.popFirst(), Packet *);
  QueuableEntity *p;
  PriorityQueue tq;

  cache->insert(this, res);
  res->my_join = CAST(cache->clone(my_join), Join *);
  res->prev_gc_time = prev_gc_time;

  //res->my_queue = my_queue; // CHECKME!!!!
  while (curr != nullptr) {
    Packet *new_pkt = CAST(cache->clone(curr), Packet *);
    res->my_queue.insert(new_pkt);
    tq.insert(curr);
    curr = CAST(my_queue.popFirst(), Packet *);
  }

  p = tq.popFirst();
  while (p != nullptr) {
    my_queue.insert(p);
    p = tq.popFirst();
  }

  return res;
}
