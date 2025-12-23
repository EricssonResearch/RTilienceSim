/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <cstdlib>
#include <climits>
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
#include "gmqprioritykernel.hh"

void GMQPriorityKernel::push(SchedulableEntity *task)
{
  int min = cpu[task->cpu].exec() ? cpu[task->cpu].exec()->getPriority() : INT_MIN;
  int min_cpu = task->cpu;
  unsigned int i;

  for (i = 0; i < n_cpus; i++) {
    int p;

    if (cpu[i].exec()) {
      p = cpu[i].exec()->getPriority();
    } else {
      p = INT_MIN;
    }
    if (p < min) {
      min = p;
      min_cpu = i;
    }
  }

  if (min_cpu >= 0) task->cpu = min_cpu;
}

void GMQPriorityKernel::pull(int c, long long int t)
{
  SchedulableEntity *max = cpu[c].exec();
  unsigned int i;

  for (i = 0; i < n_cpus; i++) {
    SchedulableEntity *t1 = q[i]->getNext();

    if ((max == NULL) || (t1 && (t1->getPriority() > max->getPriority()))) {
      if (max && (max->cpu != c)) q[max->cpu]->putTask(max);
      max = t1;
    } else {
      if (t1) q[t1->cpu]->putTask(t1);
    }
  }
  if (max && (max->cpu != c)) {
    max->cpu = c;
    q[max->cpu]->unblock(max, t);
    //MQPriorityKernel::unblock(max, t);
  }
}

void GMQPriorityKernel::unblock(SchedulableEntity *task, long long int t)
{
  if (task->cpu == -1) {
    task->cpu = 0;
  } else {
    if (task->util > 0) {
      util[task->cpu] -= task->util;
    }
  }
  push(task);
  if (task->util > 0) {
    util[task->cpu] += task->util;
  } else {
    util[task->cpu] = 0;
  }
  MQPriorityKernel::unblock(task, t);
}

void GMQPriorityKernel::block(SchedulableEntity *task, long long int t)
{
  MQPriorityKernel::block(task, t);
  pull(task->cpu, t);
}
