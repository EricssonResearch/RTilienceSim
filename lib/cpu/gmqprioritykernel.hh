#ifndef __GMQPRIORITYKERNEL_H__
#define __GMQPRIORITYKERNEL_H__

class GMQPriorityKernel: public MQPriorityKernel
{
  protected:
    virtual void push(SchedulableEntity *task);
    virtual void pull(int cpu, long long int t);
    double *util;
  public:
    virtual void unblock(SchedulableEntity *task, long long int t);
    virtual void block(SchedulableEntity *task, long long int t);
    virtual void terminate(SchedulableEntity *task) {
      if (task->cpu >= 0) {
        if (task->util > 0) {
          util[task->cpu] -= task->util;
        }
      }
    };
    GMQPriorityKernel(CPU *cpu, unsigned int m) : MQPriorityKernel(cpu, m) {
      unsigned int i;

      util = new double[m];
      for (i = 0; i < m; i++) {
        util[i] = 0;
      }
    };
};

#endif	/* __GMQPRIORITYKERNEL_H__ */
