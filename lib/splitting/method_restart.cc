/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <vector>
#include <unistd.h>
#include <map>
#include <iostream>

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
#include "statobject.hh"
#include "log.hh"
#include "distribution.hh"
#include "valobject.hh"
#include "vallog.hh"
#include "valdistribution.hh"
#include "sink.hh"
#include "source.hh"
#include "packetqueue.hh"
#include "split.hh"
#include "join.hh"
#include "replicatedqueue.hh"
#include "balancedqueues.hh"
#include "statefulqueue.hh"
#include "synchronizedstate.hh"

#include "verbose.hh"
#include "common.hh"
#include "sinksplitting.hh"
#include "statesplitting.hh"
#include "method_restart.hh"

void splitting_RESTART(StateSplitting *state)
{
  unsigned int start_lvl = 0;

  fflush(stdout);

  const std::vector<unsigned int> splits = config->splitting_config->splits;

  while (state->elp->getSize() > 0) {
    
    if (config->splitting_config->max_samples > 0 && state->sink->get_stats()->total_samples >= config->splitting_config->max_samples) {
      break;
    }

    if (verbose_enabled(VerboseModules::splitting)) std::cout << "Starting trajectory with ID " << state->sink->my_id << std::endl;

    auto stop_condition = [&state]() {
      
      if (config->splitting_config->max_samples > 0 && state->sink->get_stats()->total_samples >= config->splitting_config->max_samples) {
        return false;
      }

      // Calculate importance function
      unsigned int IF_value;
      IF_ValueStruct IF_value_struct;

      IF_value = 0;
      for (unsigned int i = 0; i < state->q.size(); i++) {
        if (state->q[i]) {
          IF_value_struct = state->q[i]->IF_value(config->splitting_config->if_value_agg_method);
          IF_value += IF_value_struct.queue_size;
        }
      }

      if (verbose_enabled(VerboseModules::splitting)) std::cout << "\tIF value: " << IF_value << std::endl;

      state->sink->add_if_value(IF_value);

      // Decide if a new level has been reached
      if (state->current_lvl == 0) {
        if (IF_value >= config->splitting_config->levels[0]) {
          state->current_lvl += 1;
          return false;
        }
        } else if (state->current_lvl >= config->splitting_config->levels.size()) {
          if (IF_value < config->splitting_config->levels.back()) {
            state->current_lvl -= 1;
            return false;
          }
        } else {
          if (IF_value >= config->splitting_config->levels[state->current_lvl]) {
            state->current_lvl += 1;
            return false;
          } else if (IF_value < config->splitting_config->levels[state->current_lvl-1]) {
            state->current_lvl -= 1;
            return false;
          }
        }
      return true;
    };

    start_lvl = state->current_lvl;
    state->sink->set_current_lvl(state->current_lvl);

    state->elp->set_last_time(config->t_max);
    state->elp->run_conditionally(stop_condition);

    if (verbose_enabled(VerboseModules::splitting)) std::cout << "Trajectory " << state->sink->my_id << " stopped, started at " << start_lvl << ", currently at " << state->current_lvl << ", terminates below " << state->termination_lvl << std::endl;

    // current lvl larger than start lvl, split
    if (state->current_lvl > start_lvl) {
      for (unsigned int i = 0; i < splits[state->current_lvl-1]-1; i++) {
        if (config->splitting_config->max_splits > 0 && state->sink->get_stats()->nbr_of_splits > config->splitting_config->max_splits) {
          return;
        }
        StateSplitting *new_state = state_clone(state);

        if (verbose_enabled(VerboseModules::splitting)) std::cout << "Trajectory " << new_state->sink->my_id << " created from " << state->sink->my_id << std::endl;

        if (new_state) {
          if (Packet::trace_enabled) {
            Packet::tf << "!! S B " << state->sink->my_id << " " << new_state->sink->my_id << std::endl;
          }
          // Reset counters and captures
          new_state->sink->reset_count();
          new_state->termination_lvl = new_state->current_lvl;
          splitting_RESTART(new_state);
          if (Packet::trace_enabled) {
            Packet::tf << "!! S E " << state->sink->my_id << " " << new_state->sink->my_id << std::endl;
          }
	}
      }

    // current lvl smaller termination lvl, terminate
    } else if (state->current_lvl < state->termination_lvl) {
      if (verbose_enabled(VerboseModules::splitting)) std::cout << "Trajectory " << state->sink->my_id << " terminated" << std::endl;

      break;
    }
  }

  state->sink->write_results();

  return;
}
