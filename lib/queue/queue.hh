/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <string>
#include <cassert>

enum IF_ValueAggregationMethod {
  sum, mean, min_mean
};

// The return type of IF_value on queues
struct IF_ValueStruct {
    double queue_size;
    unsigned int fault_count;
    unsigned int max_potential;
    
    IF_ValueStruct(
        unsigned int qs = 0.0,
        unsigned int fc = 0,
        unsigned int mp = 0
      ) :
        queue_size(qs),
        fault_count(fc),
        max_potential(mp) {}
}; 

class Queue;

#define QUEUE_STATUS_FAILED 0
#define QUEUE_STATUS_WORKING 1
#define QUEUE_STATUS_TRANSIENT 2

class Executor: public ClonableObject {
  protected:
    Queue *queue;
  public:
    virtual void wakeup(sim_time time, Packet *) = 0;
    virtual void sleep(sim_time time) = 0;
    void setQueue(Queue *q) {queue = q;}
    // fail_status is called by failing queue -> executor -> state when the failure status change
    // i.e. the actual implementation of this function should call the state's fail_status if it has one
    virtual void fail_status(sim_time /*time*/, int /*status*/, Packet * /*p*/) {};
    virtual ~Executor() {};
};

class DedicatedCore: public Executor {
  public:
    virtual void wakeup(sim_time time, Packet *);
    virtual void sleep(sim_time time);

    virtual ClonableObject *clone(ObjectCache *cache);
};


class Node_in: public ClonableObject {
  public:
    virtual ~Node_in() {};
    virtual void arrival(sim_time time, Packet *p) = 0;
};

class Node_out {
  protected:
    Node_in *next_node;
  public:
    Node_out(Node_in *next): next_node(next) {};
};

class Queue: public SimObject, public Node_in, public Node_out {
  bool preempted;
  friend DedicatedCore;
    DedicatedCore dedicated_core;
  protected:
    void serve(sim_time t);
    RandomVar *exec;
    unsigned int max_size;
    unsigned int resend_max_size;
    sim_time remaining_et;
    sim_time active_time;
    sim_time blocking_time;
    sim_time fail_time;
    sim_time start_time;
    sim_time block_time;
    PriorityQueue q;
    Event *end;
    Packet *served;
    EventList *eventlist;
    unsigned int size;
    unsigned int resend_size;
    sim_time critical_path;
    std::string name;
  public:
    Executor *executor;
    double exec_rate;
    Queue(RandomVar *c, EventList *l, Node_in *next, unsigned int max = 0, unsigned int resend_max = 0): Node_out(next), preempted(false), exec(c), max_size(max), resend_max_size(resend_max),
                                                                                                         remaining_et(0), active_time(0), blocking_time(0), fail_time(0), start_time(0), block_time(0),
                                                                                                         end(nullptr), served(nullptr), eventlist(l), size(0), resend_size(0), critical_path(0),
                                                                                                         executor(&dedicated_core), exec_rate(1.0) {
      executor->setQueue(this);
      // resends always need to be at least as large as for any packet's queue size
      if ((max_size > 0 && resend_max_size > max_size) || (resend_max_size == 0 && max_size > 0)) {
        resend_max_size = max_size;
      }
    };
    virtual void setExecutionTime(RandomVar *c) {
      exec = c;
    }
    virtual ~Queue() {
      Packet *curr =      CAST(q.popFirst(), Packet *);

      while (curr != nullptr) {
        delete curr;
        curr = CAST(q.popFirst(), Packet *);
      }
      delete exec;
      if (end) {
        eventlist->remove(end);
        delete end;
        delete served;
      }
    }
    virtual void arrival(sim_time time, Packet *p);
    virtual void action(sim_time time, Event *e);
    void setNext(Node_in *next) {
      assert(next_node == nullptr);
      next_node = next;
    }
    void discard(sim_time t);
    void setExecutor(Executor *e, unsigned int k = 0) {
      if (k == 0) {
        executor = e;
        executor->setQueue(this);
      }
    }
    virtual sim_time getActive(unsigned int id) {
      if (id != 0) {
        return 0;
      }
      return active_time;
    }
    virtual sim_time getBlocking(unsigned int id) {
      if (id != 0) {
        return 0;
      }
      return blocking_time;
    }
    virtual sim_time getFail(unsigned int id) {
      if (id != 0) {
        return 0;
      }
      return fail_time;
    }
    virtual void setCriticalPath(sim_time t) {
      critical_path = t;
    }
    void setName(std::string n) {name = n;}
    std::string getName() {return name;}
    virtual sim_time percentile(sim_time p) {return exec->percentile(p);};
    
    virtual void dispatch(sim_time time);
    void preempt(sim_time time);
    virtual unsigned int queue_size();
    virtual IF_ValueStruct IF_value(IF_ValueAggregationMethod type=IF_ValueAggregationMethod::sum);
    virtual bool is_working() {return true;};

    virtual ClonableObject *clone(ObjectCache *cache);
};

