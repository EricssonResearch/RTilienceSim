/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "sim_assert.hh"

class FailingQueue1: public Queue {
    FileVar *rnd;
  public:
    FailingQueue1(RandomVar *c, EventList *l, Node_in *next, double p, unsigned int max = 0, unsigned int resend_max = 0): Queue(c, l, next, max, resend_max) {
      double prob[] = {p, 1.0 - p};

      rnd = new FileVar(prob, 2, false);
    };
    virtual void arrival(sim_time time, Packet *p) {
      unsigned int v;

      v = rnd->sample();
      if (v) {
        Queue::arrival(time, p);
      } else {
        p->setFailTime(time);
        p->addReason("Fail before processing");
        p->fail();
      }
    };
    virtual ~FailingQueue1() {
      delete rnd;
    }

    virtual ClonableObject *clone(ObjectCache *cache);
};


