/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>

#include "simobject.hh"
#include "queuableentity.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "priorityqueue.hh"
#include "eventlist.hh"

class EventA: public Event {
  public:
    virtual int doit(void) {std::cout << "Event A fired at time " << time << "\n"; return 1;}
    EventA(long long int t) : Event(t, 51) {}; 
};

class EventB: public Event {
  public:
    virtual int doit(void) {std::cout << "Event B fired at time " << time << "\n"; return 0;}
    EventB(long long int t) : Event(t) {}
};

int main()
{
  Event *e[7];
  EventList l;

  e[0] = new EventA(10);
  l.insert(e[0]);
  e[1] = new EventA(7);
  l.insert(e[1]);
  e[2] = new EventB(15);
  l.insert(e[2]);
  e[3] = new EventB(20);
  l.insert(e[3]);
  e[4] = new EventA(17);
  l.insert(e[4]);
  e[5] = new EventB(17);
  l.insert(e[5]);
  e[6] = new EventA(22);
  l.insert(e[6]);

  l.run(23);

  delete e[2];
  delete e[3];
  delete e[5];

  return 0;
}
