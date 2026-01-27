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

IF_ValueStruct BalancedQueue::IF_value(IF_ValueAggregationMethod agg_method)
{
  IF_ValueStruct IF_value;

  if (agg_method == IF_ValueAggregationMethod::sum) {        
    // Sum up queue sizes
    unsigned int sum = 0;
    unsigned int sum_faults = 0;
    unsigned int max_potential = 0;

    for (auto item = queues.begin(); item != queues.end(); item++) {
      IF_value = item->get().IF_value(agg_method);
      sum += IF_value.queue_size;
      sum_faults += IF_value.fault_count;

      if (max_potential < IF_value.max_potential) {
        max_potential = IF_value.max_potential;
      }
    }

    return IF_ValueStruct((double) sum, sum_faults, max_potential);

  } else if (agg_method == IF_ValueAggregationMethod::mean) {
    
    double mean = 0.0;
    unsigned int max_faults = 0;
    unsigned int max_potential = 0;
     
    for (auto item = queues.begin(); item != queues.end(); item++) {
      IF_value = item->get().IF_value(agg_method);
      mean += IF_value.queue_size;
      
      if (IF_value.fault_count > max_faults) {
        max_faults = IF_value.fault_count;
      }   
      
      if (max_potential < IF_value.max_potential) {
        max_potential = IF_value.max_potential;
      }
    } 
    mean /= queues.size();

    return IF_ValueStruct(mean, max_faults, max_potential);

  } else if (agg_method == IF_ValueAggregationMethod::min_mean) {
    // min + mean queue size, for importance function
    unsigned int min = INT32_MAX;
    double mean = 0;
    unsigned int max_faults = 0;
    unsigned int max_potential =0;

    for (auto item = queues.begin(); item != queues.end(); item++) {
      IF_value = item->get().IF_value(agg_method);
      mean += IF_value.queue_size;
      if (IF_value.queue_size < min) {
        min = IF_value.queue_size;
      }
      if (IF_value.fault_count > max_faults) {
        max_faults = IF_value.fault_count;
      }
      if (IF_value.max_potential > max_potential) {
        max_potential = IF_value.max_potential;
      }
    }
    mean /= queues.size();

    return IF_ValueStruct(min + mean, max_faults, max_potential);
  }

  return IF_ValueStruct(0.0, 0, 0);

}

