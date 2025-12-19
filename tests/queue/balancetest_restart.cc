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
#include "uniformvar.hh"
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
#include "source.hh"
#include "replicatedqueue.hh"
#include "balancedqueues.hh"
#include "failingqueue1.hh"
//#include "failingqueue2.hh"
#include "sink.hh"

int main(int argc, char *argv[])
{
  RandomVar::use_internal();
  EventList el;
  double it[] = {0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,1.0};
  double ct[] = {0.0,0.0,0.5,0.0,0.0,0.0,0.0,0.5};
  double tmax = 600 * 1000;
  FileVar *arr = new FileVar(it, 10), *exec = new FileVar(ct, 8);
  unsigned int n_queues = 2, i;

  if (argc > 1) {
    n_queues = atoll(argv[1]);
  }
  if (argc > 2) {
    tmax = atoll(argv[2]);
  }

  Sink *sink = new Sink(tmax);
  //Collector collector(sink);
  Collector *collector = new Collector1(sink);
  BalancedQueue *q = new BalancedQueue(*collector, &el, sink, Resend::timeout, 3, false);
  Source source(arr, &el, q);
  int old_seed;

  std::cout << "Balanced Queue test with " << n_queues << " queues, len " << tmax << std::endl;

  for (i = 0; i < n_queues; i++) {
    Queue *iq;
    //UniformVar fail(40, 50);
    //UniformVar recover(10, 15);

    iq = new FailingQueue1(exec, &el, nullptr, 0.1);
    //iq = new FailingQueue(&exec, &el, nullptr, 0.1, 0.0, nullptr, 0.0);
    //iq = new Queue(&exec, &el, nullptr);
    //FailingQueue2(&exec, &el, nullptr, &fail, &recover);
    q->addQueue(*iq);
  }

  // Run for 100 events
  el.run_conditionally([&source](void){return source.getPackets() < 1000;});


  // Clone the event list, and get references to the cloned sink and source
  EventList *el1 = el.clone();
  Sink *sink1 = CAST(el1->cache->get_clone(sink), Sink *);
sink->print(); sink1->print();
  Source *source1 = CAST(el1->cache->get_clone(&source), Source *);
  Node_in *q1 = CAST(el1->cache->get_clone(q), Node_in *);

  // Save the random seed
  old_seed = RandomVar::grand();

  // Finish the simulation on the original eventlist
  el.run(tmax);
  sink->print();

  // Simulate the cloned eventlist too... Results should match
  RandomVar::srand(old_seed);
  el1->run(tmax);
  sink1->print();

  std::cout << "Stats:" << std::endl;
  std::cout << "Generated Packets: " << source.getGeneratedPackets() << std::endl;
  std::cout << "Dropped   Packets: " << source.getDroppedPackets()   << std::endl;
  std::cout << "Sink / Source:     " << sink->getPackets() << " / " << source.getPackets() << " = " << double(sink->getPackets()) / double(source.getPackets()) << std::endl;

  for (i = 0; i < n_queues; i++) {
    std::cout << "Queue " << i << " was active for " << q->getActive(i) << " / " << tmax << " = " << double(q->getActive(i)) / double(tmax) << std::endl;
  }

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
