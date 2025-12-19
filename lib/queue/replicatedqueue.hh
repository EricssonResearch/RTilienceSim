/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <map>
#include <set>
#include <vector>
#include <cassert>

enum Resend {
  none, critical, deadline, timeout, dynamic
};

class Collector: public Node_in, public Node_out {
    std::map<unsigned int, unsigned long long int> last_pkt;
    unsigned long long int getLast(unsigned int id) {
      std::map<unsigned int, unsigned long long int>::iterator i = last_pkt.find(id);

      if (i == last_pkt.end()) return 0;
      return i->second;
    }
  public:
    Collector(Node_in *next): Node_out(next) {};
    virtual ~Collector() {}
    virtual void arrival(sim_time time, Packet *p);
    virtual bool isMissing(unsigned int id, unsigned long long int a) {
      return a > getLast(id);
    }
    virtual void waitFor(unsigned int id, unsigned long long int a) {
      (void)id; (void)a;
    }

    virtual ClonableObject *clone(ObjectCache *cache);
};

class Collector1: public Collector {
    unsigned int gc_tout;
    unsigned int max_set_size;
    std::map<unsigned int, std::set<unsigned long long int>> missing;
  public:
    Collector1(Node_in *next, unsigned int t = 50, unsigned int s = 16): Collector(next), gc_tout(t), max_set_size(s) {};
    virtual ~Collector1() {}
    virtual void arrival(sim_time time, Packet *p);
    virtual bool isMissing(unsigned int id, unsigned long long int a) {
      std::map<unsigned int, std::set<unsigned long long int>>::iterator i = missing.find(id);
      if (i == missing.end()) return false;
      return i->second.find(a) != i->second.end();
    }
    virtual void waitFor(unsigned int id, unsigned long long int a) {
      std::map<unsigned int, std::set<unsigned long long int>>::iterator i = missing.find(id);
      if (i == missing.end()) {
	std::set<unsigned long long int> s{a};
        missing[id] = s;
      } else {
	if (i->second.size() > max_set_size) {
	  /* Do some GC */
	  std::set<unsigned long long int>::iterator p;

	  for (p = i->second.begin(); p != i->second.end();) {
            assert(*p != a);
	    if (*p < a - gc_tout) {
	      p = i->second.erase(p);
	    } else {
              p++;
	    }
	  }
	} else {
          assert(i->second.find(a) == i->second.end());
	}
        i->second.insert(a);
      }
    }

    virtual ClonableObject *clone(ObjectCache *cache);
};

class Collector2: public Collector {
    std::vector<std::pair<int, unsigned long long int>> received;
    unsigned int ring_size;
    unsigned int ring_position;
  public:
    Collector2(Node_in *next, unsigned int size = 16): Collector(next), ring_size(size), ring_position(0) {
      unsigned int i;

      for (i = 0; i < ring_size; i++) {
        received.push_back(std::pair<int, unsigned long long int>(-1, 0));
      }
    };
    virtual ~Collector2() {}
    virtual void arrival(sim_time time, Packet *p);
    virtual bool isMissing(unsigned int id, unsigned long long int a) {
      unsigned int i;

      for (i = 0; i < ring_size; i++) {
        if (received[i] == std::pair<int, unsigned long long int>(id, a)) {
          return false;
	}
      }

      return true;
    }
    virtual void waitFor(unsigned int id, unsigned long long int a) {
      (void)id; (void)a;
    }

    virtual ClonableObject *clone(ObjectCache *cache);
};


class RetransmitEvent : public Event {
    Packet *pkt;
  public:
    RetransmitEvent(sim_time t, Packet *p, int prio = 50) : Event(t, prio), pkt(p) {
    }
    ~RetransmitEvent() {
      delete pkt;
    }
    Packet *getPacket() {
      Packet *res = pkt;
      pkt = nullptr;
      return res;
    }

    virtual ClonableObject *clone(ObjectCache *cache)
    {
      RetransmitEvent *res = new RetransmitEvent(time, nullptr, priority);
      ClonableObject *o = DCAST(obj, ClonableObject *);

      cache->insert(this, res);
      res->obj = DCAST(cache->clone(o), SimObject *);
      res->pkt = CAST(cache->clone(pkt), Packet *);

      return res;
    };
};

class ReplicatedQueue: public Queue {
    Queue &q1;
    Queue &q2;
    Collector &collector;
    Resend type;
    unsigned int tout;
  public:
    ReplicatedQueue(Queue &primary, Queue &secondary, Collector &c, EventList *l, Node_in *next, Resend s = Resend::critical, unsigned int t = 0): Queue(nullptr, l, next), q1(primary), q2(secondary), collector(c), type(s), tout(t) {
      if (type == Resend::critical && tout != 0) {
        std::cerr << "WARNING: Replicated queue for critical node with timeout " << tout << " != 0\n";
      }
      q1.setNext(&collector);
      q2.setNext(&collector);
    };
    virtual void arrival(sim_time time, Packet *p);
    virtual void action(sim_time time, Event *e);

    virtual ClonableObject *clone(ObjectCache *cache);
};

