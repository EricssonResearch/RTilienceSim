/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "sim_assert.hh"

class FailingQueue3: public Queue {
    FileVar *rnd;
  public:
    FailingQueue3(RandomVar *c, EventList *l, Node_in *next, double p, unsigned int max = 0, unsigned int resend_max = 0): Queue(c, l, next, max, resend_max) {
      double prob[] = {p, 1.0 - p};

      rnd = new FileVar(prob, 2, false);
    };
    virtual void action(sim_time time, Event *e)
    {
      unsigned int v;

      v = rnd->sample();
      if (v) {
        Queue::action(time, e);
      } else {
        assert(e == end);
        assert(served);
        executor->fail_status(time, QUEUE_STATUS_TRANSIENT, served);  // served only borrowed during call
        fail_time += time - start_time;
        served->setFailTime(time);
        served->addReason("Fail after processing");
        served->fail();
        served = CAST(q.popFirst(), Packet *);
        end = nullptr;
        if (served) {
          remaining_et -= time - start_time;
          start_time = 0;
          size--;
          serve(time);
        } else {
          assert(size == 0);
          executor->sleep(time);
        }
      }
    }

    virtual ClonableObject *clone(ObjectCache *cache);
};


