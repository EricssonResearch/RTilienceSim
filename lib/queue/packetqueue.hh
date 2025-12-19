/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class PktQueue : public PriorityQueue {
    unsigned int t_threshold;
  public:
    PktQueue(unsigned int thr = 512): PriorityQueue(), t_threshold(thr) {};
    using PriorityQueue::insert;
    void insert(Packet *e);
    Packet *remove(const Packet *e);
    bool contains(Packet *e);
    void do_gc(sim_time t);
};
