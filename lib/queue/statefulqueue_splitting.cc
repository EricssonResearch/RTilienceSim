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
#include "statefulqueue.hh"

unsigned int StatefulQueue::queue_size()
{
  return queue->queue_size();
}

IF_ValueStruct StatefulQueue::IF_value(IF_ValueAggregationMethod agg_method)
{
  return queue->IF_value(agg_method);
}

