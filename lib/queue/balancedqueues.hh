/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef __BALANCEDQUEUES_HH__
#define __BALANCEDQUEUES_HH__

#include <map>
#include <set>
#include <vector>
#include <tuple>
#include <cstdint>

enum BalanceType {
  rr, sticky, semisticky
};

class BalancedQueueMeta {
  unsigned long first;
  unsigned long second;
  public:
    BalancedQueueMeta(unsigned long f=0, unsigned long s=0): first(f), second(s) {}
    unsigned long get(int resend) {if (resend==0) return first; else return second;}
    void inc(int resend) {if (resend==0) first++; else second++;}
    void dec(int resend) {if (resend==0) first--; else second--;}
};

class BalancedQueue: public Queue {
    std::vector<std::reference_wrapper<Queue>> queues;
    std::vector<std::reference_wrapper<BalancedQueueMeta>> metas;
    Collector &collector;
    Resend type;
    unsigned int tout;
    unsigned int current_queue;
    const bool slotted;
    const double lateness_threshold;  // Not used code commented out
    std::map<std::tuple<unsigned int, unsigned int>, unsigned int> sticky;
    BalanceType balance_type;
    Queue* getAndUpdateQueue(Packet *p);
    Queue* getQueue(Packet *p);
  public:
    BalancedQueue(Collector &c, EventList *l, Node_in *next, Resend s = Resend::critical, unsigned int t = 0, bool slot = true, BalanceType bt = BalanceType::rr): Queue(nullptr, l, next), collector(c), type(s), tout(t), current_queue(0), slotted(slot), lateness_threshold(1.1), balance_type(bt) {
      if (type == Resend::critical && tout != 0) {
        std::cerr << "WARNING: Replicated queue for critical node with timeout " << tout << " != 0\n";
      }
    };
    ~BalancedQueue() {
      bool first = true;

      for (auto q : queues) {
        if (first) {
          first = false;
	} else {
          q.get().setExecutionTime(nullptr);
	}
        delete &(q.get());
      }
      for (auto m : metas) {
        delete &(m.get());
      }
      delete &collector;
    }
    void addQueue(Queue &q) {
      queues.push_back(q);
      q.setNext(&collector);
      metas.push_back(*new BalancedQueueMeta(0, 0));
    };
    virtual void arrival(sim_time time, Packet *p);
    virtual void action(sim_time time, Event *e);
    virtual sim_time getActive(unsigned int i) {
      return queues.at(i).get().getActive(0);
    }
    void setExecutor(Executor *e, unsigned int i) {
      queues.at(i).get().setExecutor(e, 0);
    }
    virtual sim_time getFail(unsigned int i) {
      return queues.at(i).get().getFail(0);
    }
    virtual sim_time getBlocking(unsigned int i) {
      return queues.at(i).get().getBlocking(0);
    }
    virtual unsigned int queue_size();
    virtual IF_ValueStruct IF_value(IF_ValueAggregationMethod type=IF_ValueAggregationMethod::sum);

    virtual ClonableObject *clone(ObjectCache *cache);
};

#endif
