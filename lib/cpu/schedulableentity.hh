/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class SchedulableEntity: public QueuableEntity {
  protected:
    EventList *eventlist;
    Kernel *kernel;
    int id;			// FIXME: Is this really needed???
  public:
    SchedulableEntity(Kernel *k, EventList *l): eventlist(l), kernel(k) {}
    void setPriority(long long int prio) {priority = prio;};
    virtual void dispatch(long long int t) = 0;
    virtual void preempt(long long int t) = 0;
    double util;		// FIXME: Is this really needed???
    int cpu;
    virtual long long int getAbsDeadline(void) = 0;
};
