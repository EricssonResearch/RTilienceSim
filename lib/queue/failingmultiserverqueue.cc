/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <cassert>

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"
#include "randomvar.hh"
#include "filevar.hh"
#include "sporadicevent.hh"
#include "packet.hh"
#include "queue.hh"
#include "multiserverqueue.hh"
#include "failingmultiserverqueue.hh"

void FailingMultiServerQueue::set_failure_event(sim_time t, unsigned int i)
{
  unsigned int t_fail;

  t_fail = 1;
  while (fail->sample() == 1) {
    t_fail += 1;
  }
  efail[i] = new Event(t + t_fail);
  efail[i]->setObject(this);
  eventlist->insert(efail[i]);
}

void FailingMultiServerQueue::action(sim_time time, Event *e)
{
  unsigned int i;

  for (i = 0; i < servers; i++) {
    if (e == erecover[i]) {
      assert(down[i]);
      assert(efail[i] == nullptr);
      down[i] = false;
      served[i] = CAST(q.popFirst(), Packet *);
      if (served[i]) {
        size--;
        serve(time, i);
      } else {
        assert(size == 0);
      }

      set_failure_event(time, i);

      erecover[i] = nullptr;
      return;
    }
    if (e == efail[i]) {
      unsigned int t_recover;

      assert(down[i] == false);
      down[i] = true;
      if (served[i]) {
        assert(end[i]);
        eventlist->remove(end[i]);
	end[i] = nullptr;
        arrival(time, served[i]);
        active_time += time - start_times[i];
        start_times[i] = 0;
      } else {
        assert(start_times[i] == 0);
        served[i] = &fake_pkt;	// So that "served" is not nullptr and arrive() will not send anything to this server
      }

      assert(erecover[i] == nullptr);
      t_recover = 2;
      while (recover->sample() == 1) {
        t_recover += 1;
      }
      erecover[i] = new Event(time + t_recover);
      erecover[i]->setObject(this);
      eventlist->insert(erecover[i]);
      efail[i] = nullptr;

      return;
    }
  }

  MultiServerQueue::action(time, e);
}

