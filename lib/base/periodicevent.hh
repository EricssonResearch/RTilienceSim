/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef PERIODICEVENT_H
#define PERIODICEVENT_H

class PeriodicEvent : public Event {
  private:
    sim_time period;
    EventList *list;
  public:
    PeriodicEvent(sim_time offset, sim_time period, EventList *l /*PeriodicSource *s*/);
    virtual int doit(void);
};

#endif /* PERIODICEVENT_H */
