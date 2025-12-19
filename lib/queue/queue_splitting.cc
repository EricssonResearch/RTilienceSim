/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "sim_assert.hh"

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"
#include "randomvar.hh"
#include "sporadicevent.hh"
#include "packet.hh"
#include "queue.hh"

unsigned int Queue::queue_size()
{
  return size;
}

IF_ValueReturnType Queue::IF_value(IF_ValueType type)
{
  (void)type;
  unsigned int cnt = 0;
  QueuableEntity *e = q.next(nullptr);
  Packet *p = nullptr;

  while (e != nullptr) {
    cnt++;
    e = q.next(e);
    p = CAST(e, Packet *);
    if (p) {
      cnt += p->getTotalResend();
    }
  }
  if (served) {
    cnt += served->getTotalResend();
  }

  return std::make_tuple(size, cnt);
}

