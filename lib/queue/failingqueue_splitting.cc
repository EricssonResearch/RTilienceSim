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

IF_ValueReturnType FailingQueue::IF_value(IF_ValueType type)
{
  IF_ValueReturnType IF_value = Queue::IF_value(type);

  return IF_value;
}
