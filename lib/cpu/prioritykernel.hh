/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef __PRIORITYKERNEL_H__
#define __PRIORITYKERNEL_H__

class PriorityKernel: public Kernel
{
  private:
    CPU *cpu;
    PriorityQueue ready;
    SchedulableEntity *schedule(void);
  public:
    PriorityKernel(CPU *c) {cpu = c;};
    ~PriorityKernel() {delete cpu;};
    virtual void unblock(SchedulableEntity *task, long long int t);
    virtual void block(SchedulableEntity *task, long long int t);
    SchedulableEntity *getNext(void) {
      SchedulableEntity *next = schedule();
      return next;
    }
    void putTask(SchedulableEntity *t) {ready.insert(t);}
};

#endif	/* __PRIORITYKERNEL_H__ */
