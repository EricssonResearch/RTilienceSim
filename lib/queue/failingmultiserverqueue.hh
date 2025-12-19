/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <vector>

class FailingMultiServerQueue: public MultiServerQueue {
    FileVar *fail;
    FileVar *recover;
    std::vector<bool> down;
    std::vector<Event *> erecover;
    std::vector<Event *> efail;
    void set_failure_event(sim_time t, unsigned int i);
    Packet fake_pkt;	// Only used to mark "served" as busy in case of failure
  public:
    FailingMultiServerQueue(RandomVar *c, EventList *l, Node_in *next, double pf, double pr, unsigned int n = 1, unsigned int max = 0, unsigned int resend_max = 0): MultiServerQueue(c, l, next, n, max, resend_max), down(n), erecover(n), efail(n), fake_pkt(666, 666, nullptr) {
      unsigned int i;
      double prob[] = {pf, 1.0 - pf};

      fail = new FileVar(prob, 2);

      prob[0] = pr;
      prob[1] = 1.0 - pr;
      recover = new FileVar(prob, 2);

      for (i = 0; i < n; i++) {
        set_failure_event(0, i);
      }
    };
    //virtual void arrival(sim_time time, Packet *p);
    virtual void action(sim_time time, Event *e);
};

