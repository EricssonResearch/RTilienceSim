/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class State: public ClonableObject {
  protected:
    std::string name;
  public:
    State(std::string n): name(n) {};
    virtual ~State(){}
    virtual int requestState(sim_time time, Packet *p) = 0;
    virtual int getState(sim_time time, Packet *p, SimObject *e) = 0;
    virtual int setState(sim_time time, Packet *p, SimObject *e) = 0;
    // fail_status is called by failing queue -> executor -> state when the failure status change
    // the Packet is ONLY BORROWED during the call, i.e. will be deleted when the call returns
    virtual void fail_status(sim_time time, int status, Packet *p) = 0;
    virtual bool can_handle(sim_time, Packet *) {return true;}
    virtual void update_pull_state(sim_time, Packet *) = 0;
    virtual void print(void) = 0;
};

class StatefulQueue;
class Committer: public Node_in {
    StatefulQueue &my_queue;
  public:
    Committer(StatefulQueue &q): my_queue(q) {};
    virtual void arrival(sim_time time, Packet *p);

    virtual ClonableObject *clone(ObjectCache *cache);
};

class StateEvent : public Event {
  protected:
    Packet *pkt;
  private:
    /* type:           */
    /* read  = 1       */
    /* write = 2       */
    /* verify = 3      */
    unsigned int type;	//FIXME: Use an enumeration
    bool update_state;
  public:
    StateEvent(sim_time t, Packet *p, unsigned int why, int prio = 50, bool update_state = false) : Event(t, prio), pkt(p), type(why), update_state(update_state) {
    }
    virtual ~StateEvent() {
      delete pkt;
    }
    Packet *getPacket() {
      Packet *res = pkt;
      pkt = nullptr;
      return res;
    }
    unsigned int getWhy() {
      return type;
    }
    bool getUpdateState() {
      return update_state;
    }

    virtual ClonableObject *clone(ObjectCache *cache);
};

class StatefulExecutor: public SimObject, public Executor {
    StatefulQueue &my_queue;
    State *&state;
  public:
    StatefulExecutor(StatefulQueue &q, State *&s): my_queue(q), state(s) {};
    virtual void wakeup(sim_time time, Packet *p) {
      p->setQueueTime(time);
      int delay = state->getState(time, p, this);

      if (delay < 0) {
        queue->discard(time);
        p->setDropTime(time);
        p->addReason("get state failed");
        p->drop();
      }
    }
    virtual void fail_status(sim_time time, int status, Packet *p) {
      // Packet is only borrowed during call
      state->fail_status(time, status, p); 
    }
    virtual void sleep(sim_time time) {
      queue->preempt(time);
    };
    virtual void action(sim_time time, Event *e);

    virtual ClonableObject *clone(ObjectCache *cache);
};


class StatefulQueue: public Queue {
  friend class Committer;
  friend class StatefulExecutor;
    Queue *queue;
    State *state;
    Committer out;
    StatefulExecutor my_executor;
  public:
    StatefulQueue(State *s, EventList *l, Node_in *next): Queue(nullptr, l, next), state(s), out(*this), my_executor(*this, state) {
    };
    virtual ~StatefulQueue() {
      delete queue;
      delete state;
    }
    void setQueue(Queue *q) {
      queue = q;
      queue->setNext(&out);
      queue->setExecutor(&my_executor);
    };
    virtual void setExecutionTime(RandomVar *c) {
      queue->setExecutionTime(c);
    }
    virtual sim_time getFail(unsigned int id) {
      if (queue != nullptr) {
        return queue->getFail(id);
      }
      return fail_time;
    }
    virtual void arrival(sim_time time, Packet *p);
    virtual void action(sim_time time, Event *e);
    virtual sim_time getActive(unsigned int i) {
      return queue->getActive(i);
    }
    virtual sim_time getBlocking(unsigned int i) {
      return queue->getBlocking(i);
    }
    void commit(sim_time time, Packet *p);
    virtual unsigned int queue_size();
    virtual IF_ValueStruct IF_value(IF_ValueAggregationMethod type=IF_ValueAggregationMethod::sum);
    virtual bool is_working() {return queue->is_working();}

    virtual ClonableObject *clone(ObjectCache *cache);
};
