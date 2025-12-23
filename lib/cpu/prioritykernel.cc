/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <cstdlib>
#include <cassert>

#include "simobject.hh"
#include "queuableentity.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "randomvar.hh"
#include "priorityqueue.hh"
#include "eventlist.hh"
#include "sporadicevent.hh"
#include "statobject.hh"
#include "waitobject.hh"
#include "avgobject.hh"
#include "kernel.hh"
#include "schedulableentity.hh"
#include "cpu.hh"
#include "prioritykernel.hh"

SchedulableEntity *PriorityKernel::schedule(void)
{
  return CAST(ready.popFirst(), SchedulableEntity *);
}

void PriorityKernel::unblock(SchedulableEntity *task, long long int t)
{
  ready.insert(task);
  if (cpu->exec()) ready.insert(cpu->exec());
  cpu->dispatch_task(schedule(), t);
}

void PriorityKernel::block(SchedulableEntity *task, long long int t)
{
  (void)task; assert(cpu->exec() == task);
  cpu->dispatch_task(schedule(), t);
}
