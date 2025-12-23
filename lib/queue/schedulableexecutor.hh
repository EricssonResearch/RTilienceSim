/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class SchedulableExecutor : public Executor, public SchedulableEntity
{
    bool active;
  public:
    SchedulableExecutor(Kernel *k, EventList *l) : SchedulableEntity(k, l), active(false) {priority = 0;}
    /* Inherited from task */
    virtual void dispatch(sim_time t) {queue->dispatch(t);}
    virtual void preempt(sim_time t) {queue->preempt(t);}
    /* Inherited from executor */
    virtual void wakeup(sim_time t, Packet *); // send activation to my kernel
    virtual void sleep(sim_time t);  // send deactivation to my kernel
    virtual ClonableObject *clone(ObjectCache *) {abort();};
    virtual long long int getAbsDeadline(void) {return -1;};
};

