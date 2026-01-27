/* Copyright (c) 2024-2026 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"
#include "randomvar.hh"
#include "packet.hh"
#include "queue.hh"
#include "link.hh"

void Link::arrival(sim_time time, Packet *p)
{
  p->print();
  p->clear();
  next_node->arrival(time, p);
}

ClonableObject *Link::clone(ObjectCache *cache)
{
  Link *l = new Link(CAST(cache->clone(next_node), Node_in *));
  cache->insert(this, l);
  return l;
}
