/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <map>
#include <set>

class SynchronizedState;

class StateSync: public ClonableObject {
  protected:
    EventList *event_list;
    std::map<unsigned int, std::reference_wrapper<SynchronizedState>> instances;
    std::map<unsigned int, unsigned int> flow_last_pkt_id;
  public:
    StateSync(EventList *l) : event_list(l) {};
    virtual ~StateSync() {}
    int register_state(unsigned int n, SynchronizedState &s) {
      if (instances.find(n) != instances.end()) {
        return -1;
      }
      instances.insert(std::pair<unsigned int,std::reference_wrapper<SynchronizedState>>(n,s));

      return 0;
    };
    std::set<unsigned int> get_instances(void) {
      std::set<unsigned int> res;

      for (auto n = instances.begin(); n != instances.end(); n++) {
        res.insert(n->first);
      }

      return res;
    }
    void warm_state(SynchronizedState *state);
    void set_last_seen_packet(Packet *p) {
      unsigned int flow_id = p->getFlowID();
      unsigned int pkt_id = p->getPktID();
      auto search_last = flow_last_pkt_id.find(flow_id);
      // Monotonic increasing packet id of latest state write across all distributed states
      // std::cout << "set last " << flow_id << " " << pkt_id << std::endl;
      if (search_last == flow_last_pkt_id.end()) {
        flow_last_pkt_id[flow_id] = pkt_id;
      } else {
        if (search_last->second < pkt_id) {
          search_last->second = pkt_id;
        }
      }
    }
    unsigned int get_last_seen_packet(Packet *p) {
      unsigned int flow_id = p->getFlowID();
      return get_last_seen_packet(flow_id);
    }
    unsigned int get_last_seen_packet(unsigned int flow_id) {
      auto search_last = flow_last_pkt_id.find(flow_id);
      // Latest state written across all distributed states
      if (search_last == flow_last_pkt_id.end()) {
        return 0;
      } else {
        return search_last->second;
      }
    }

    // "from" is int instead of unsigned int because maybe we can specify from=-1 to pull from any node (the first one that replies?)
    virtual int pull(sim_time time, Packet *p, unsigned int puller, int from) = 0;
    // "to" is int instead of unsigned int because maybe we can specify to=-1 to push to all instances
    virtual int push(sim_time time, Packet *p, unsigned int from, int to) = 0;
    virtual void future_write(sim_time time, Packet *p, SynchronizedState *state) = 0;
    // For handling future write (via push) or read (via pull)
    virtual void print(void) {};
};

class StateSyncDist: public StateSync {
    RandomVar *get_delay;
    RandomVar *remote_set_delay;
    RandomVar *local_set_delay;
    RandomVar *forward_delay;
  public:
    StateSyncDist(EventList *l, RandomVar *get, RandomVar *remote_set, RandomVar *local_set = nullptr, RandomVar *forward = nullptr): StateSync(l), get_delay(get), remote_set_delay(remote_set), local_set_delay(local_set), forward_delay(forward) {
    };
    virtual ~StateSyncDist() {
      delete get_delay;
      delete remote_set_delay;
      delete local_set_delay;
      delete forward_delay;
    }
    virtual int pull(sim_time time, Packet *p, unsigned int puller, int from);
    virtual int push(sim_time time, Packet *p, unsigned int from, int to);
    virtual void future_write(sim_time time, Packet *p, SynchronizedState *state);
    virtual void print(void) {
      char get_delay_buff[32] = {0};
      char set_delay_buff[32] = {0};

      get_delay->dump(get_delay_buff);
      remote_set_delay->dump(set_delay_buff);
      std::cout << " get_delay: " << get_delay_buff << " set_delay: " << set_delay_buff << " ";
    }

    virtual ClonableObject *clone(ObjectCache *cache);
};

class SynchronizedState: public State, public SimObject {
    static unsigned int id;
    unsigned int state_id;
    StateSync *statesync;
    EventList *event_list;
    std::map<unsigned int, unsigned int> local;
    std::map<unsigned int, unsigned int> local_unavailable;
    std::map<unsigned int, std::pair<sim_time, unsigned int>> future_writes;
    StateEvent *warm_state_event;
    bool working;
    bool state_fail;
  public:
    SynchronizedState(EventList *l, StateSync *s, std::string n = ""): State(n), state_id(id), statesync(s), event_list(l), warm_state_event(nullptr), working(true), state_fail(false) {
      if (statesync) statesync->register_state(id++, *this);
    };
    virtual ~SynchronizedState() {
      //delete statesync;
      delete warm_state_event;
    }
    virtual int requestState(sim_time time, Packet *p);
    virtual int getState(sim_time time, Packet *p, SimObject *e);
    virtual int setState(sim_time time, Packet *p, SimObject *e);
    void set_state_fail(bool f) {state_fail = f;}
    int read(sim_time time, Packet *p);
    void write(sim_time time, Packet *p);
    void write(unsigned int flow_id, unsigned int pkt_id);
    int state_check(sim_time time, Packet *p);
    int state_unavailable(sim_time time, Packet *p);
    unsigned int getStateId() {return state_id;};
    virtual void fail_status(sim_time time, int status, Packet *p);
    virtual void action(sim_time time, Event *e);
    void set_future_write(sim_time time, unsigned int flow_id, unsigned int pkt_id) {future_writes[flow_id] = std::pair<sim_time, unsigned int>(time, pkt_id);}
    void print(void) {
      statesync->print();
      std::cout << " state_fail: " << (state_fail ? "true" : "false");
    }
    virtual void update_pull_state(sim_time, Packet * p) {
      if (working) {
        // response from pull, update state
        auto flow_id = p->getFlowID();
        auto pkt_id = p->getPktID();
        auto search = local.find(flow_id);
        if (search == local.end() && pkt_id > 0) {
          local[flow_id] = pkt_id - 1;
        } else {
          if (search->second < pkt_id - 1 && pkt_id > 0) {
            search->second = pkt_id - 1;
          }
        }
      }
    }
  
    virtual bool can_handle(sim_time t, Packet * p) {return working && (read(t, p) == 0 || state_check(t, p) == -1);}

    virtual ClonableObject *clone(ObjectCache *cache);
};

