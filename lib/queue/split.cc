/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <cstdlib>
#include <cstring>
#include <cassert>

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
#include "split.hh"

void Split::arrival(sim_time time, Packet *p)
{
  unsigned int i;

  for (i = 1; i < size; i++) {
    Packet *p1;

    p1 = new Packet(p);
    next_nodes[i]->arrival(time, p1);
  }
  next_nodes[0]->arrival(time, p);
}

ClonableObject *Split::clone(ObjectCache *cache)
{
  Split *res = new Split(size);
  unsigned int i;

  cache->insert(this, res);
  for (i = 0; i < size; i++) {
    res->next_nodes[i] = CAST(cache->clone(next_nodes[i]), Node_in *);
  }
  res->cnt = cnt;
  
  return res;
}

