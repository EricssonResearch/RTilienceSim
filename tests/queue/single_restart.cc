/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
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
#include "filevar.hh"
#include "sporadicevent.hh"
//#include "statobject.hh"
//#include "stat.hh"
//#include "waitobject.hh"
//#include "waitstat.hh"
//#include "avgobject.hh"
#include "statobject.hh"
#include "log.hh"
#include "distribution.hh"
#include "valobject.hh"
#include "vallog.hh"
#include "valdistribution.hh"
#include "packet.hh"
#include "queue.hh"
#include "multiserverqueue.hh"
#include "source.hh"
#include "sink.hh"

#define LEN 600 * 1000

int main()
{
  RandomVar::use_internal();
  EventList el;
  double it[] = {0.0,0.6,0.4};
  double ct[] = {0.6,0.3,0.1};
  FileVar *arr = new FileVar(it, 3), *exec = new FileVar(ct, 3);
  Sink *sink = new Sink(LEN);
  Node_in   *q = new Queue(exec, &el, sink);
  Source source(arr, &el, q);
  int old_seed;

  // Run for 1000 events
  el.run_conditionally([&source](void){return source.getPackets() < 1000;});

  // Clone the event list, and get references to the cloned sink and source
  EventList *el1 = el.clone();
  Sink *sink1 = CAST(el1->cache->get_clone(sink), Sink *);
  Source *source1 = CAST(el1->cache->get_clone(&source), Source *);
  Node_in *q1 = CAST(el1->cache->get_clone(q), Node_in *);

  // Save the random seed
  old_seed = RandomVar::grand();

  // Finish the simulation on the original eventlist
  el.run(LEN);
  sink->print();

  // Simulate the cloned eventlist too... Results should match
  RandomVar::srand(old_seed);
  el1->run(LEN);
  sink1->print();

  source.delete_stats();
  source1->delete_stats();
  delete sink;
  delete sink1;
  delete source1;
  delete q;
  delete q1;
  delete el1;

  return 0;
}
