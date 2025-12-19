/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <cassert>

#include "simobject.hh"
#include "queuableentity.hh"
#include "clonableobject.hh"
#include "packet.hh"
#include "priorityqueue.hh"

#include "packetqueue.hh"

void PktQueue::insert(Packet *e)
{
  assert(!this->contains(e));
  PriorityQueue::insert(e);
}

Packet *PktQueue::remove(const Packet *e)
{
  Packet *res;

  res = CAST(first, Packet *);
  while (res) {
    if (res->isEqual(e)) {
      PriorityQueue::remove(res);

      return res;
    }

    res = CAST(res->next, Packet *);
  }

  return nullptr;
}

bool PktQueue::contains(Packet *e)
{
  Packet *temp;

  temp = CAST(first, Packet *);
  while (temp != nullptr) {
    if (temp->isEqual(e)) return true;
    temp = CAST(temp->next, Packet *);
  }

  return false;
}

void PktQueue::do_gc(sim_time time)
{
  Packet *res;

  res = CAST(first, Packet *);
  while (res) {
    Packet *next = CAST(res->next, Packet *);

    if (res->response_time(time) > t_threshold) {
      PriorityQueue::remove(res);
      delete res;
    }

    res = next;
  }
}
