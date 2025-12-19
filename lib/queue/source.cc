/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <cstdlib>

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
#include "source.hh"

unsigned int Source::flows;
PacketStats *Source::static_stats;

ClonableObject *Source::clone(ObjectCache *cache)
{
  Source *res = new Source(nullptr, cache->get_eventlist(), nullptr, 0);
  SporadicEvent *new_arrival;

  cache->insert(this, res);
  res->next_node = CAST(cache->clone(next_node), Node_in *);
  new_arrival = CAST(cache->clone(arrival), SporadicEvent *);

  cache->get_eventlist()->remove(res->arrival);
  delete res->arrival;
  res->arrival = new_arrival;
  res->flow_id = flow_id;
  res->cnt = cnt;
  res->stats = CAST(cache->clone(stats), PacketStats *);

  return res;
}
