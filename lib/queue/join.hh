/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class Join;
class JoinIn: public Node_in {
    Join *my_join;
    PktQueue my_queue;
    sim_time prev_gc_time;
    sim_time gc_period;
  public:
    JoinIn(sim_time gc_p = 1000): my_join(nullptr), prev_gc_time(0), gc_period(gc_p) {};
    virtual ~JoinIn() {
      Packet *curr =      CAST(my_queue.popFirst(), Packet *);

      while (curr != nullptr) {
        delete curr;
        curr = CAST(my_queue.popFirst(), Packet *);
      }
    }
    virtual void arrival(sim_time time, Packet *p);
    bool has(Packet *p) {
      return my_queue.contains(p);
    }
    void clean(const Packet *p) {
      Packet *p1 = my_queue.remove(p);

      delete p1;
    }
    void setJoin(Join *s) {
      my_join = s;
    };
    virtual ClonableObject *clone(ObjectCache *cache);
};

class Join: public ClonableObject, public Node_out {
    JoinIn **inputs;
    //EventList *eventlist;
    unsigned int size;
    unsigned int cnt;
  public:
    Join(/*EventList *l, */Node_in *next, unsigned int n): Node_out(next) /*, eventlist(l)*/ {
      unsigned int i;

      inputs  = new JoinIn*[n];
      for (i = 0; i < n; i++) {
        inputs[i] = new JoinIn;
        inputs[i]->setJoin(this);
      }
      size = n;
      cnt = 0;
    };
    virtual ~Join() {
      unsigned int i;
      for (i = 0; i < size; i++) {
        delete inputs[i];
      }
      delete[] inputs;
    }
    bool internal_arrival(JoinIn *in, sim_time time, Packet *p);
    Node_in *get_next_input(void)
    {
      if (cnt == size) {
        return nullptr;
      }
      return inputs[cnt++];
    }
    virtual ClonableObject *clone(ObjectCache *cache);
};

