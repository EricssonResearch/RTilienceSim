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
  unsigned int qs = 0;
  if (served != nullptr) {
    qs++; // The packet currently being served should also count towards the total queue length
  }
  return qs + size;
}

IF_ValueStruct Queue::IF_value(IF_ValueAggregationMethod agg_method)
{
  (void)agg_method;
  unsigned int cnt = 0;
  unsigned int mp = 0;
  QueuableEntity *e = q.next(nullptr);
  Packet *p = nullptr;

  while (e != nullptr) {
    cnt++;
    e = q.next(e);
    p = CAST(e, Packet *);
    if (p) {
      cnt += p->getTotalResend();
      if (mp < p->getPotentialDelay()) {
          mp = p->getPotentialDelay();
      }
    }
  }
  if (served) {
    cnt += served->getTotalResend();
    if (mp < served->getPotentialDelay()) {
        mp = served->getPotentialDelay();
    }

  }

  return IF_ValueStruct(size, cnt, mp);

}

