/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef SPORADICEVENT_H
#define SPORADICEVENT_H

class SporadicEvent : public Event {
  private:
    RandomVar *ia;
    EventList *list;
  public:
    SporadicEvent(sim_time offset, RandomVar *t, EventList *l);
    ~SporadicEvent() {
      delete ia;
    }
    virtual int doit(void);
    RandomVar *getInterarrival(void) {
      return ia;
    }
    virtual ClonableObject *clone(ObjectCache *cache);
};

#endif /* SPORADICEVENT_H */

