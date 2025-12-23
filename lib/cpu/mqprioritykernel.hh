#ifndef __MQPRIORITYKERNEL_H__
#define __MQPRIORITYKERNEL_H__

class MQPriorityKernel: public Kernel
{
  protected:
    CPU *cpu;
    PriorityKernel **q;
    unsigned int n_cpus;
  public:
    virtual void unblock(SchedulableEntity *task, long long int t);
    virtual void block(SchedulableEntity *task, long long int t);
    MQPriorityKernel(CPU *c, unsigned int m);
    ~MQPriorityKernel(void);
};

#endif	/* __MQPRIORITYKERNEL_H__ */
