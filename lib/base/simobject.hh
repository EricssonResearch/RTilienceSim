/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef SIMOBJECT_H
#define SIMOBJECT_H
class Event;

class SimObject
{
  public:
    virtual void action(sim_time time, Event *e) = 0;
};

#endif /* SIMOBJECT_H */
