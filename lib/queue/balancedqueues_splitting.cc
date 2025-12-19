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
#include "replicatedqueue.hh"
#include "flows.hh"
#include "balancedqueues.hh"

unsigned int BalancedQueue::queue_size()
{
  unsigned int sum = 0;
  
  for (auto i = queues.begin(); i != queues.end(); i++) {
    sum += (*i).get().queue_size();
  }

  return sum;
}

IF_ValueReturnType BalancedQueue::IF_value(IF_ValueType type)
{
  IF_ValueReturnType IF_value;

  if (type == IF_ValueType::sum) {        
    // Sum up queue sizes
    unsigned int sum = 0;
    unsigned int sum_faults = 0;

    for (auto i = queues.begin(); i != queues.end(); i++) {
      IF_value = (*i).get().IF_value(type);
      sum += std::get<0>(IF_value);
      sum_faults += std::get<1>(IF_value);
    }

    return std::make_tuple(sum, sum_faults);
  } else if (type == IF_ValueType::min_mean) {
    // min + mean queue size, for importance function
    unsigned int min = INT32_MAX;
    unsigned int mean = 0;
    unsigned int max_faults = 0;

    for (auto i = queues.begin(); i != queues.end(); i++) {
      IF_value = (*i).get().IF_value(type);
      mean += std::get<0>(IF_value);
      if (std::get<0>(IF_value) < min) {
        min = std::get<0>(IF_value);
      }
      if (std::get<1>(IF_value) > max_faults) {
        max_faults = std::get<1>(IF_value);
      }
    }
    mean /= queues.size();

    return  std::make_tuple(min + mean, max_faults);
  }

  return std::make_tuple(0, 0);
}

