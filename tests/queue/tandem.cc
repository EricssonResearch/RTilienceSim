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

#define LEN 600 * 1000

int main()
{
  double lambda1 = 0.5;
  double mu1 = 0.5;
  double mu2 = 0.7;
  EventList el;
  ExponentialVar *arr = new ExponentialVar(lambda1), *exec1 = new ExponentialVar(mu1), *exec2 = new ExponentialVar(mu2);
  //Delta arr(60), exec1(80), exec2(20);
  Sink *sink = new Sink(LEN);
  Node_in   *q2 = new Queue(exec2, &el, sink);
  Node_in   *q1 = new Queue(exec1, &el, q2);
  //Node_out *source = new Source(&arr, &el, q1);
  Source source(arr, &el, q1);

  el.run(LEN);
  sink->print();

  source.delete_stats();
  delete sink;
  delete q1;
  delete q2;

  return 0; 
}
