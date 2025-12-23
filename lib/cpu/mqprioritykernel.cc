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
#include "mqprioritykernel.hh"

void MQPriorityKernel::unblock(SchedulableEntity *task, long long int t)
{
  assert(task->cpu >= 0);
  assert(task->cpu < int(n_cpus));

  q[task->cpu]->unblock(task, t);
}

void MQPriorityKernel::block(SchedulableEntity *task, long long int t)
{
  assert(task->cpu >= 0);
  assert(task->cpu < int(n_cpus));

  q[task->cpu]->block(task, t);
}

MQPriorityKernel::MQPriorityKernel(CPU *c, unsigned int m)
{
  unsigned int i;

  n_cpus = m;
  cpu = c;
  q = new PriorityKernel*[m];

  for (i = 0; i < m; i++) {
    q[i] = new PriorityKernel(&cpu[i]);
  }
}

MQPriorityKernel::~MQPriorityKernel(void)
{
  unsigned int i;

  for (i = 0; i < n_cpus; i++) {
    delete q[i];
  }
  delete[] q;
}
