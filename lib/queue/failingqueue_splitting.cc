/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"
#include "randomvar.hh"
#include "filevar.hh"
#include "sporadicevent.hh"
#include "packet.hh"
#include "queue.hh"
#include "failingqueue.hh"

IF_ValueStruct FailingQueue::IF_value(IF_ValueAggregationMethod agg_method)
{
  IF_ValueStruct IF_value = Queue::IF_value(agg_method);

  return IF_value;
}
