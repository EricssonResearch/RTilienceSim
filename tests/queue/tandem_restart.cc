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
#include "exponentialvar.hh"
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
#include "source.hh"
#include "sink.hh"

#define LEN 5000 

int main()
{
  RandomVar::use_internal();
  double lambda1 = 0.5;
  double mu1 = 0.6;
  double mu2 = 0.7;
  EventList el;
  ExponentialVar *arr = new ExponentialVar(lambda1, 1), *exec1 = new ExponentialVar(mu1, 1), *exec2 = new ExponentialVar(mu2, 1);
  //Delta arr(60), exec1(80), exec2(20);
  Sink *sink = new Sink(LEN);
  Node_in   *q2 = new Queue(exec2, &el, sink);
  Node_in   *q1 = new Queue(exec1, &el, q2);
  //Node_out *source = new Source(&arr, &el, q1);
  Source source(arr, &el, q1);
  int old_seed;

  // Run for 1000 events
  el.run_conditionally([&source](void){return source.getPackets() < 1000;});

  // Clone the event list, and get references to the cloned sink and source
  EventList *el1 = el.clone();
  Sink *sink1 = CAST(el1->cache->get_clone(sink), Sink *);
  Source *source1 = CAST(el1->cache->get_clone(&source), Source *);
  Node_in *q11 = CAST(el1->cache->get_clone(q1), Node_in *);
  Node_in *q12 = CAST(el1->cache->get_clone(q2), Node_in *);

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
  delete q1;
  delete q2;
  delete q11;
  delete q12;
  delete el1;

  return 0; 
}
