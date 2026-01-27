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
#include "statobject.hh"
#include "log.hh"
#include "distribution.hh"
#include "valobject.hh"
#include "vallog.hh"
#include "valdistribution.hh"
#include "sink.hh"
#include "source.hh"
#include "packetqueue.hh"
#include "split.hh"
#include "join.hh"
#include "replicatedqueue.hh"
#include "balancedqueues.hh"
#include "statefulqueue.hh"
#include "synchronizedstate.hh"

#include "verbose.hh"
#include "common.hh"
#include "sinksplitting.hh"
#include "statesplitting.hh"

StateSplitting *state_clone(StateSplitting *s)
{
  StateSplitting *new_state = new StateSplitting;

  //new_state->elp = CAST(s->elp->clone(), EventList *);
  new_state->elp = s->elp->clone();
  if (new_state->elp == nullptr) {
    delete new_state;

    return nullptr;
  }
  new_state->sink = CAST(new_state->elp->cache->get_clone(s->sink), SinkSplitting *);
  new_state->current_lvl = s->current_lvl;
  new_state->termination_lvl = 0;	// FIXME: find an invalid value that can be identified as such!

  for (const auto &q: s->q) {
    new_state->q.push_back(CAST(new_state->elp->cache->get_clone(q), Queue *));
  }

  for (const auto &s: s->splits) {
    new_state->splits.push_back(CAST(new_state->elp->cache->get_clone(s), Split *));
  }

  for (const auto &ss: s->statesyncs) {
    new_state->statesyncs.push_back(CAST(new_state->elp->cache->get_clone(ss), StateSync *));
  }

  for (const auto &s: s->sources) {
    new_state->sources.push_back(CAST(new_state->elp->cache->get_clone(s), Source *));
  }

  for (const auto &j: s->joins) {
    new_state->joins.push_back(CAST(new_state->elp->cache->get_clone(j), Join *));
  }

  new_state->paths = s->paths;

  return new_state;
};

void state_delete(StateSplitting *s)
{
  for (auto &q: s->q) {
    delete q;
  }
  for (const auto &s: s->splits) {
    delete s;
  }
  for (const auto &ss: s->statesyncs) {
    delete ss;
  }

  if (s->sources[0]) {
    s->sources[0]->delete_stats();
  }
  for (const auto &s: s->sources) {
    delete s;
  }
  for (const auto &j: s->joins) {
    delete j;
  }
  delete s->sink;
  delete s->elp;

  delete s;
}
