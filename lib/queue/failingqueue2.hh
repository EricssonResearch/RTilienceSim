/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "sim_assert.hh"

class FailingQueue2: public Queue {
    FileVar *failure;
    FileVar *recovery;
    Event *fail;
    Event *recover;
    bool working;
  public:
    FailingQueue2(RandomVar *c, EventList *l, Node_in *next, double f, FileVar *recovery, unsigned int max = 0, unsigned int resend_max = 0): Queue(c, l, next, max, resend_max), recovery(recovery), fail(nullptr), recover(nullptr), working(true) {
      if (f > 0) {
        unsigned int t;

        failure = new FileVar(f);

        t = failure->sample();
        // std::cout << name << " fail: " << t << std::endl;
        fail = new Event(t);
        fail->setObject(this);
        eventlist->insert(fail);
      } else {
        failure = nullptr;
        fail = nullptr;
      }
    };
    virtual void arrival(sim_time time, Packet *p) {
      // std::cout << name << " FQ2-arrival " << time << " " << (working? "work":"idle") << std::endl;
      if (working) {
        Queue::arrival(time, p);
      } else {
        p->setFailTime(time);
        p->addReason("Fail before processing not working");
        p->fail();
      }
    };
    virtual void action(sim_time time, Event *e) {
      // std::cout << name << " FQ2-action " << time << " " << (working? "work":"idle") << " " << (e==fail? "fail":"recover") << std::endl;
      if (e == fail) {
        unsigned int t;
        Packet *p;

        t = recovery->sample();
        // std::cout << name << " recover: " << t << std::endl;
        recover = new Event(time + t);
        recover->setObject(this);
        eventlist->insert(recover);
        fail = nullptr;
        working = false;
        fail_time += t;
        if (end) {
          assert(served);
          assert_ge_x(remaining_et, 0);
          eventlist->remove(end);
          delete end;
          executor->fail_status(time, QUEUE_STATUS_FAILED, served);  // served only borrowed during call
          served->setFailTime(time);
          served->addReason("Fail during processing not working");
          served->fail();
          end = nullptr;
          served = nullptr;
          active_time += time - start_time;
          start_time = 0;
          remaining_et = 0;
        } else {
	  // served can be != nullptr if the queue asked for execution to the executor,
	  // but has not been dispatched yet
	  // The FailingQueue2::dispatch() function will eventually drop it
          executor->fail_status(time, QUEUE_STATUS_FAILED, nullptr);
          assert_x(start_time, 0);
        }
        p = CAST(q.popFirst(), Packet *);
        while (p) {
          executor->fail_status(time, QUEUE_STATUS_FAILED, p);
          p->setFailTime(time);
          p->setQueueTime(time);
          p->addReason("Fail during queueing not working");
          p->fail();
          size--;
          p = CAST(q.popFirst(), Packet *);
        }
        assert(size == 0);
      } else if (e == recover) {
        unsigned int t;

        t = failure->sample();
        fail = new Event(time + t);
        fail->setObject(this);
        eventlist->insert(fail);
        recover = nullptr;
        working = true;
        executor->fail_status(time, QUEUE_STATUS_WORKING, nullptr);
      } else {
        Queue::action(time, e);
      }
    };
    virtual void dispatch(sim_time time)
    {
      if (working) {
        Queue::dispatch(time);
      } else {
        remaining_et = 0;
        served->setFailTime(time);
        served->addReason("Fail justbefore processing not working");
        served->fail();
        served = nullptr;
        block_time = 0;		// CHECKME!!!
	// Potential issue, here: the queue has an arrival at time t; between serve (wakeup) and dispatch, the queue fails, but then the queue heals before dispatch... When dispatch arrives, we enter the other path ("working" is true again), even if we should enter this one
      }
    };
    virtual bool is_working() {return working;};

    virtual ClonableObject *clone(ObjectCache *cache);
};


