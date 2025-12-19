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
  EventList el;
  double it[] = {0.0,0.6,0.4};
  double ct[] = {0.6,0.3,0.1};
  FileVar *arr = new FileVar(it, 3), *exec = new FileVar(ct, 3);
  //Delta arr(60), exec1(80), exec2(20);
  Sink *sink = new Sink(LEN);
  //Node_in   *q = new Queue(&exec, &el, sink);
  Node_in   *q = new MultiServerQueue(exec, &el, sink, 8);
  //Node_out *source = new Source(&arr, &el, q1);
  Source source(arr, &el, q);

  el.run(LEN);
  sink->print();

  source.delete_stats();
  delete sink;
  delete q;

  return 0; 
}
