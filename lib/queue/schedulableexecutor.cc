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
#include "sporadicevent.hh"
#include "packet.hh"
#include "queue.hh"
#include "statobject.hh"
#include "waitobject.hh"
#include "avgobject.hh"
#include "kernel.hh"
#include "schedulableentity.hh"
#include "cpu.hh"
#include "schedulableexecutor.hh"

void SchedulableExecutor::wakeup(sim_time time, Packet *)
{
  if (active == false) {
    active = true;
    kernel->unblock(this, time);
  } else {
    queue->dispatch(time);
  }
}
void SchedulableExecutor::sleep(sim_time time)
{
  assert(active == true);
  active = false;
  kernel->block(this, time);
}

