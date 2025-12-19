/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "queuableentity.hh"
#include "clonableobject.hh"
#include "packet.hh"
std::ofstream Packet::tf;
bool Packet::trace_enabled = false;

void TimeTrack::setArrivalTime(sim_time t, std::string name) {
    if (arrival_time != 0) {
        // This is a reused packet, print it before reuse
        print();
        reason = "";
    }
    this->name = name;
    arrival_time = t;
    stateful_time = 0;
    get_state_time = 0;
    queue_time = 0;
    exec_start_time = 0;
    exec_stop_time = 0;
    set_state_time = 0;
    end_time = 0;
    drop_time = 0;
    fail_time = 0;
    join_time = 0;
    dedup_time = 0;
}
void TimeTrack::setStatefulTime(sim_time t, std::string subname) {
    if (this->name == "" && this->subname != "") {
        // This is a reused packet (without using balanced queue), print it before reuse
        print();
        reason = "";
    }
    if (arrival_time == 0) {
        // No name when Stateful is called indicate arrival_time has not been set due to that BalancedQueue is not used.
        arrival_time = t;
    }
    this->subname = subname;
    stateful_time = t;
    get_state_time = 0;
    queue_time = 0;
    exec_start_time = 0;
    exec_stop_time = 0;
    set_state_time = 0;
    end_time = 0;
    drop_time = 0;
    fail_time = 0;
    join_time = 0;
    dedup_time = 0;
}

ClonableObject *Packet::clone(ObjectCache *cache)
{
    Packet *res = new Packet(this, false);

    cache->insert(this, res);
    res->stats = CAST(cache->clone(stats), PacketStats *);

    return res;
}

ClonableObject *PacketStats::clone(ObjectCache *cache)
{
    PacketStats *res = new PacketStats();

    cache->insert(this, res);
//    *res = *this;	FIXME: How should we handle these counters when cloning???

    return res;
}
