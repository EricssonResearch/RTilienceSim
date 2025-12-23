/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "sim_assert.hh"

class FailingQueue : public Queue {
    FileVar *fail_before_rnd;
    FileVar *fail_after_rnd;
    FileVar *failure;
    FileVar *recovery;
    Event *fail_event;
    Event *recover_event;
    bool working;

  public:
    FailingQueue(RandomVar *c, EventList *l, Node_in *next, double p1, double f2, FileVar *recovery2, double p3, unsigned int max = 0, unsigned int resend_max = 0)
        : Queue(c, l, next, max, resend_max), recovery(recovery2), fail_event(nullptr), recover_event(nullptr), working(true) {
        // Initialize the random variables for failures before and after processing
        double prob_before[] = {p1, 1.0 - p1};
        fail_before_rnd = new FileVar(prob_before, 2, false);

        double prob_after[] = {p3, 1.0 - p3};
        fail_after_rnd = new FileVar(prob_after, 2, false);

        // Set up the initial failure event
        if (f2 > 0.0) {
          // Initialize the failure random variable for failures during processing
          failure = new FileVar(f2);
          unsigned int t = failure->sample();
          fail_event = new Event(t);
          fail_event->setObject(this);
          eventlist->insert(fail_event);
        } else {
          // Since not setting up a first failure event, it will not switch between working and nonworking
          failure = nullptr;
	  fail_event = nullptr;
        }
    }
    virtual ~FailingQueue() {
      delete fail_before_rnd;
      delete fail_after_rnd;
      delete failure;
      delete recovery;
      if (fail_event) {
        eventlist->remove(fail_event);
        delete fail_event;
      }
      if (recover_event) {
        eventlist->remove(recover_event);
        delete recover_event;
      }
    }

    virtual void arrival(sim_time time, Packet *p) {
        if (working) {
            // Handle temporary failure before processing
            unsigned int v = fail_before_rnd->sample();
            if (v == 0) {
                executor->fail_status(time, QUEUE_STATUS_TRANSIENT, p);  // p only borrowed during call
                p->setFailTime(time);
                p->addReason("Fail before processing");
                p->fail();
                return;
            }
            Queue::arrival(time, p);
        } else {
            // If not working, fail the packet
            p->setFailTime(time);
            p->addReason("Fail before processing not working");
            p->fail();
        }
    }

    virtual void action(sim_time time, Event *e) {
        if (e == fail_event) {
            // Handle failure during processing
            unsigned int t = recovery->sample();
            recover_event = new Event(time + t);
            recover_event->setObject(this);
            eventlist->insert(recover_event);
            fail_event = nullptr;
            working = false;
            fail_time += t;

            // Fail the packet currently being processed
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
                executor->fail_status(time, QUEUE_STATUS_FAILED, nullptr);
                assert_x(start_time, 0);
            }

            // Fail all packets in the queue
            Packet *p = CAST(q.popFirst(), Packet *);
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
        } else if (e == recover_event) {
            // Handle recovery
            unsigned int t = failure->sample();
            fail_event = new Event(time + t);
            fail_event->setObject(this);
            eventlist->insert(fail_event);
            recover_event = nullptr;
            working = true;
            executor->fail_status(time, QUEUE_STATUS_WORKING, nullptr);
        } else if (e == end) {
            // Handle failure after processing
            unsigned int v = fail_after_rnd->sample();
            if (v == 0) {
                // Fail the packet after processing
                assert(served);
                executor->fail_status(time, QUEUE_STATUS_TRANSIENT, served);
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
            } else {
                // No failure after processing
                Queue::action(time, e);
            }
        } else {
            // Other events
            Queue::action(time, e);
        }
    }

    virtual void dispatch(sim_time time) {
        if (working) {
            Queue::dispatch(time);
        } else {
            // Fail the packet if the queue is not working
            remaining_et = 0;
            if (served) {
                served->setFailTime(time);
                served->addReason("Fail just before processing not working");
                served->fail();
                served = nullptr;
                block_time = 0;
            }
        }
    }

    virtual bool is_working() { return working; }
    virtual IF_ValueStruct IF_value(IF_ValueAggregationMethod type=IF_ValueAggregationMethod::sum);

    virtual ClonableObject *clone(ObjectCache *cache);
};
