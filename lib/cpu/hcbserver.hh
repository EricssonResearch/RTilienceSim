#ifndef HCBSERVER_H
#define HCBSERVER_H

class HCBServer : public CBServer
{
  protected:
    Event *replenish;
  public:
    HCBServer(unsigned int max_budget,  unsigned int period, Kernel *k, EventList *l) : CBServer(max_budget, period, k, l) {
      replenish = NULL;
    };
    virtual void action(long long int time, Event *e);
};

#endif	/* HCBSERVER_H */

