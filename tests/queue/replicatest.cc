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
#include "failingqueue1.hh"
//#include "failingqueue2.hh"
#include "sink.hh"

int main()
{
  EventList el;
  double it[] = {0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,1.0};
  double ct[] = {0.0,0.0,0.5,0.0,0.0,0.0,0.0,0.5};
  sim_time tmax = 600 * 1000 * 1000;
  FileVar *arr = new FileVar(it, 10), *exec1 = new FileVar(ct, 8), *exec2 = new FileVar(ct, 8);
  Sink *sink = new Sink(tmax);
  //Queue q1(&exec, &el, nullptr);
  //Queue q2(&exec, &el, nullptr);
  FailingQueue1 q1(exec1, &el, nullptr, 0.1);
  FailingQueue1 q2(exec2, &el, nullptr, 0.1);
  //UniformVar fail(40, 50);
  //UniformVar recover(10, 15);
  //FailingQueue2 q1(&exec, &el, nullptr, &fail, &recover);
  //FailingQueue2 q2(&exec, &el, nullptr, &fail, &recover);
  //Collector collector(sink);
  Collector1 collector(sink);
  Node_in   *q = new ReplicatedQueue(q1, q2, collector, &el, sink, Resend::timeout, 3);
  //Node_in   *q = new Queue(&exec, &el, sink);
  Source source(arr, &el, q);

  el.run(tmax);
  sink->print();
  std::cout << "Queue 1 was active for " << q1.getActive(0) << " / " << tmax << " = " << double(q1.getActive(0)) / double(tmax) << std::endl;
  std::cout << "Queue 2 was active for " << q2.getActive(0) << " / " << tmax << " = " << double(q2.getActive(0)) / double(tmax) << std::endl;

  source.delete_stats();
  delete sink;
  delete q;

  return 0; 
}
