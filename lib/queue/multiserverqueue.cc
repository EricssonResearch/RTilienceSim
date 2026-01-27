/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <cstdlib>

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
#include "multiserverqueue.hh"

void MultiServerQueue::serve(sim_time t, unsigned int i)
{
  unsigned int c = exec->sample();

  end[i] = new Event(t + c);
  end[i]->setObject(this);
  eventlist->insert(end[i]);
  assert_x(start_times[i], 0);
  start_times[i] = t;
}

void MultiServerQueue::arrival(sim_time t, Packet *p)
{
  unsigned int i;

  for (i = 0; i < servers; i++) {
    if (served[i] == nullptr) {
      assert(end[i] == nullptr);
      served[i] = p;
      serve(t, i);

      return;
    }
  }
  if (max_size && size == max_size) {
    p->drop(t);
    return;
  }
  size++;
  q.insert(p);
}

void MultiServerQueue::action(sim_time time, Event *e)
{
  unsigned int i;

  for (i = 0; i < servers; i++) {
    if (e == end[i]) {
      assert(served[i]);
      active_time += time - start_times[i];
      start_times[i] = 0;
      next_node->arrival(time, served[i]);
      served[i] = CAST(q.popFirst(), Packet *);
      if (served[i]) {
        size--;
        serve(time, i);
      } else {
        assert(size == 0);
        end[i] = nullptr;
      }

      return;
    }
  }

  abort();
}

ClonableObject *MultiServerQueue::clone(ObjectCache *)
{
  abort();
}
