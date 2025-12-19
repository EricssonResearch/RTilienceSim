/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <vector>

class MultiServerQueue: public Queue {
  protected:
    std::vector<Event *>end;
    std::vector<Packet *>served;
    std::vector<sim_time>start_times;
    unsigned int servers;
    virtual void serve(sim_time t, unsigned int queue);
  public:
    MultiServerQueue(RandomVar *c, EventList *l, Node_in *next, unsigned int n = 1, unsigned int max = 0, unsigned int resend_max = 0): Queue(c, l, next, max, resend_max), end(n), served(n), start_times(n), servers(n) {};
    virtual void arrival(sim_time time, Packet *p);
    virtual void action(sim_time time, Event *e);

    virtual ClonableObject *clone(ObjectCache *cache);
};
