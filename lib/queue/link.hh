/* Copyright (c) 2024-2026 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class Link: public Node_in, public Node_out {
  public:
    Link(Node_in *next): Node_out(next) {};
    virtual ~Link() {};
    virtual void arrival(sim_time time, Packet *p);
    virtual ClonableObject *clone(ObjectCache *cache);
};
