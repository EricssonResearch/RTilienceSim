/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "queuableentity.hh"
#include "clonableobject.hh"
#include "packet.hh"
std::ofstream Packet::tf;
bool Packet::trace_enabled = false;

void TimeTrack::clear(void) {
    this->name = "";
    this->subname = "";
    arrival_time = INVALID_TIME;
    stateful_time = INVALID_TIME;
    get_state_time = INVALID_TIME;
    queue_time = INVALID_TIME;
    exec_start_time = INVALID_TIME;
    exec_stop_time = INVALID_TIME;
    set_state_time = INVALID_TIME;
    end_time = INVALID_TIME;
    drop_time = INVALID_TIME;
    fail_time = INVALID_TIME;
    join_time = INVALID_TIME;
    dedup_time = INVALID_TIME;
}

ClonableObject *Packet::clone(ObjectCache *cache)
{
    Packet *res = new Packet(this, false);

    cache->insert(this, res);
    res->stats = CAST(cache->clone(stats), PacketStats *);
    static_cast<TimeTrack&>(*res) = static_cast<const TimeTrack&>(*this);

    return res;
}

ClonableObject *PacketCopy::clone(ObjectCache *cache)
{
    PacketCopy *res = new PacketCopy(this);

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
