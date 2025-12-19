/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>

#include "simobject.hh"
#include "queuableentity.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "priorityqueue.hh"
#include "eventlist.hh"
#include "periodicevent.hh"

class PeriodicSource: public SimObject {
  public:
    virtual void action(sim_time time, Event *e);
};

void PeriodicSource::action(sim_time time, Event *)
{
  std::cout << "Periodic event at time " << time << std::endl;
}

int main()
{
  Event *s1, *s2;
  EventList l;
  PeriodicSource o;

  s1 = new PeriodicEvent(5.2, 20.1, &l);
  s2 = new PeriodicEvent(0.5, 15, &l);
  s1->setObject(&o);
  s2->setObject(&o);

  l.run(100);

  return 0;
}
