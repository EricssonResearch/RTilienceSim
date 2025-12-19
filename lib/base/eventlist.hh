/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef EVENTLIST_H
#define EVENTLIST_H

#include <cassert>

class EventList : public PriorityQueue {
  private:
    sim_time last_time;
  public:
    ObjectCache *cache;
    EventList(void);
    virtual ~EventList() {
      QueuableEntity *p;

      p = popFirst();
      while (p) {
        QueuableEntity *p1 = p->next;
        delete p;
        p = p1;
      }
      delete cache;
    }
    virtual int insert(QueuableEntity *e);
    void run(sim_time time);
    template<typename Functor> void run_conditionally(Functor f) {
      bool done = false;

      while (!done) {
        Event *e;
        QueuableEntity *p;

        p = popFirst();
        e = CAST(p, Event *);
        if (e) {
          assert(e->getTime() >= 0);
          assert(e->getTime() < last_time);
          if (e->doit()) delete e;
          done = !f();
        } else {
          done = true;
        }
      }
    }
    EventList *clone(void);
    void set_last_time(sim_time time);
};

#endif /* EVENTLIST_H */
