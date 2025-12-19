/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/


class DummyState: public State {
    unsigned int get_delay;
    unsigned int set_delay;
    EventList *event_list;
  public:
    DummyState(EventList *l, unsigned int g, unsigned int s): State(""), get_delay(g), set_delay(s), event_list(l) {};
    virtual int requestState(sim_time time, Packet *p);
    virtual int getState(sim_time time, Packet *p, SimObject *e);
    virtual int setState(sim_time time, Packet *p, SimObject *e);
    virtual void fail_status(sim_time time, int status, Packet *p) = 0;
};


