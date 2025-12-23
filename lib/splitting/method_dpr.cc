/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <vector>
#include <unistd.h>
#include <map>
#include <iostream>
#include <numeric>
#include <cmath>
#include <algorithm>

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
#include "method_dpr.hh"

void splitting_DPR(StateSplitting *state, bool autotune) // = false
{

  
  // maybe not needed: if state->sink->get_stats()->total_samples > config->splitting_config->max_samples then return

  unsigned int start_lvl = 0;

  fflush(stdout);

  RandomVar U;

  while (state->elp->getSize() > 0) { 
    
    // end autotuning if enough samples has been gathered
    if (autotune && !(state->sink->get_stats()->total_samples < config->splitting_config->autotune_samples)) {
      break;
    }

    if (config->splitting_config->max_samples > 0 && state->sink->get_stats()->total_samples >= config->splitting_config->max_samples) {
      break;
    }

    if (verbose_enabled(VerboseModules::splitting)) std::cout << "Starting trajectory with ID " << state->sink->my_id << std::endl;

    auto stop_condition = [&state, autotune]() {

      // abort event loop for autotuning if enough samples have been gathered
      if (autotune && state->sink->get_stats()->total_samples > config->splitting_config->autotune_samples) {
        return false;
      }
 
      if (config->splitting_config->max_samples > 0 && state->sink->get_stats()->total_samples >= config->splitting_config->max_samples) {
        return false;
      }

      IF_ValueStruct IF_value_struct;
			unsigned int IF_value = 0;
			if (config->splitting_config->importance_function == ImportanceFunction::ql_sum) {
				for (unsigned int i = 0; i < state->q.size(); i++) {
					if (state->q[i]) {
						IF_value_struct = state->q[i]->IF_value(config->splitting_config->if_value_agg_method);
						IF_value += IF_value_struct.queue_size;
				  }
				}

		    IF_value = std::ceil(IF_value * config->splitting_config->if_scale); 
			} else if (config->splitting_config->importance_function == ImportanceFunction::ql_mean_weighted) {
        // calculate importance function based on the average over all queue's IF_value weighted by its normalized execution rate
        // As suggested in the paper "Eﬃcient Rare Event Simulation Using DPR for Multidimensional Parameter Spaces"
			  unsigned int nbr_of_queues = 0;
        double IF_value_precision = 0.0;

        for (unsigned int i = 0; i < state->q.size(); i++) {
          if (state->q[i]) {
            IF_value_struct = state->q[i]->IF_value(config->splitting_config->if_value_agg_method);
            IF_value_precision += IF_value_struct.queue_size * state->q[i]->exec_rate;
            //IF_value_precision += IF_value_struct.fault_count * state->q[i]->exec_rate * config->splitting_config->if_fault_weight;
            nbr_of_queues++;
            // std::cout << "(" << std::get<0>(IF_value_tuple)  << ", " << std::get<1>(IF_value_tuple) << "), ";
          }
        }
        // std::cout << std::endl;
        if (nbr_of_queues > 0) {
          IF_value = std::ceil(IF_value_precision * config->splitting_config->if_scale / nbr_of_queues);
        }
      } else if (config->splitting_config->importance_function == ImportanceFunction::pot_max) {

        // Find the maximum potential delay amongst the packets, and the current queue length
        unsigned int current_potential = 0;
        unsigned int max_potential_delay = 0;
        for (unsigned int i = 0; i < state->q.size(); i++) {
          if (state->q[i]) {
            current_potential += state->q[i]->queue_size();
            IF_value_struct = state->q[i]->IF_value(config->splitting_config->if_value_agg_method);
            if (max_potential_delay < IF_value_struct.max_potential) {
              max_potential_delay = IF_value_struct.max_potential;
            }
          }
        }

        // Add the new potential delay to the newly arrived packet (if the event is an arrival event)
        // Compare and update the max potential delay as necessary.
        for (unsigned int i = 0; i < state->sources.size(); i++) {
          if (state->sources[i] && state->sources[i]->getPreviousSentPacket()) {
            Packet *prev_packet = state->sources[i]->getPreviousSentPacket();
            if (prev_packet->getPotentialDelay() == 0) {
              prev_packet->setPotentialDelay(current_potential);

              if(current_potential > max_potential_delay) {
                max_potential_delay = current_potential;
              }

              break; // At most 1 packet is added at each event
            }
          }
        }

        IF_value = max_potential_delay > 0 ? max_potential_delay - 1 : 0;

      }

      // all importance function values above our maximum belongs to the final subset
      if (IF_value >= state->sink->nbr_of_subsets) {
        IF_value = state->sink->nbr_of_subsets-1;
      }

      // map the importance function to the new subset ordering
      unsigned int subset = state->sink->reorder_old2new[IF_value];

      if (verbose_enabled(VerboseModules::splitting)) std::cout << "\t Process " << getpid() << " IF value: " << IF_value << " subset: " << subset << std::endl;

      state->sink->add_if_value(subset);

      // abort if we reach a new subset
      if (subset != state->current_lvl) {
        state->current_lvl = subset;
        return false;
      }

      return true;
    };

    start_lvl = state->current_lvl;
    state->sink->set_current_lvl(state->current_lvl);
    state->elp->set_last_time(config->t_max);

    // run the event loop until the stopping condition returns false
    state->elp->run_conditionally(stop_condition);

    if (verbose_enabled(VerboseModules::splitting)) std::cout << "Trajectory " << state->sink->my_id << " stopped, started at " << start_lvl << ", currently at " << state->current_lvl << ", terminates at " << state->termination_lvl << std::endl;

    // current lvl larger than start lvl, split
    if (state->current_lvl > start_lvl) {

      if (verbose_enabled(VerboseModules::splitting)) std::cout << "Starting splitting for " << state->sink->my_id << std::endl;

      // The number of splits going from subset i to subset j is given by the fraction of their
      // subset oversampling factors, i.e. R_ij = mu_j / mu_i.
      // As this is not necessarily an integer, we draw either floor(R_ij) or ceil(R_ij) such that
      // E[p*floor(R_ij) + (1-p)*ceil(R_ij)] = R_ij
      double R_mean = state->sink->mu_reorder[state->current_lvl] / state->sink->mu_reorder[start_lvl];

      if (R_mean > 1) {
        double p_low = 1 - (R_mean - std::floor(R_mean));
        double r = U.draw();
        unsigned int R;
        if (r < p_low) {
          R = static_cast<unsigned int>(std::floor(R_mean));
        } else {
          R = static_cast<unsigned int>(std::ceil(R_mean));
        }

        if (verbose_enabled(VerboseModules::splitting)) std::cout << "\tSplitting factor " << R_mean << ", r = " << r << ", R = " << R << std::endl;

        if (R > 1) {

          // Set the tickets for the subtrajectories. This is a DPR thing that allows it to jump from subset i to
          // subset i + j when j > 1. The ticketing system basically sets a random termination lvl for each copy based
          // on the oversampling factors on each subset level between i and i+j.
          std::vector<unsigned int> tickets;
          unsigned int n = state->current_lvl - start_lvl;

          std::vector<double> tickets_probs(n, 1);
          if (n > 1) {
            std::vector<double> ticket_prob_cumsum(n);
            for (unsigned int i = 0; i < n; i++) {
              tickets_probs[i] = (state->sink->mu_reorder[i + start_lvl + 1] - state->sink->mu_reorder[i + start_lvl]) /
                (state->sink->mu_reorder[state->current_lvl] - state->sink->mu_reorder[start_lvl]);
                if (i == 0) {
                  ticket_prob_cumsum[0] = tickets_probs[0];
                } else {
                  ticket_prob_cumsum[i] = tickets_probs[i] + ticket_prob_cumsum[i-1];
                }
            }

            tickets = std::vector<unsigned int>(R-1);
            for (unsigned int i = 0; i < R-1; i++) {
              r = U.draw();
              unsigned int k = 0;
              while (r > ticket_prob_cumsum[k]) {
                k++;
              }
              tickets[i] = start_lvl + k + 1;
            }
          } else {
            // if we only moved one subset level then all tickets are the current level.
            tickets = std::vector<unsigned int>(R-1, state->current_lvl);
          }

          if (verbose_enabled(VerboseModules::splitting)) {

            std::cout << "\ttickets: [";
            for (unsigned int i = 0; i < R-1; i++) {
              std::cout << tickets[i] << ", ";
            }
            std::cout << "]" << std::endl;

            std::cout << "\tticket probs: [";
            for (unsigned int i = 0; i < n; i++) {
              std::cout << tickets_probs[i] << ", ";
            }
            std::cout << "]" << std::endl;
          }

          // generate the R-1 subtrajectories
          for (unsigned int i = 0; i < R-1; i++) {
            if (config->splitting_config->max_splits > 0 && state->sink->get_stats()->nbr_of_splits > config->splitting_config->max_splits) {
              return;
            }
            StateSplitting *new_state = state_clone(state);

            if (new_state) {

              if (verbose_enabled(VerboseModules::splitting)) std::cout << "Trajectory " << new_state->sink->my_id << " created from " << state->sink->my_id << std::endl;
              
              // reset counters and captures
              new_state->sink->reset_count();

              // set termination level of subtrajectory to its ticket
              new_state->termination_lvl = tickets[i];

              unsigned int nbr_of_splits = new_state->sink->get_stats()->nbr_of_splits;
              if (nbr_of_splits % 500 == 0) {
                std::cout << "[" << new_state->sink->my_id << "] Total number of splits: " << nbr_of_splits << 
                " samples: " << new_state->sink->get_stats()->total_samples << " R: " << R << " sub-split: " << i;
                if (isatty(STDOUT_FILENO)) {
                  std::cout << "\r" << std::flush;
                } else {
                  std::cout << std::endl;
                }
              }
              splitting_DPR(new_state, autotune);		// ??? CHECK
              state_delete(new_state);
            }
          }
        }
      }

    // current lvl smaller termination lvl, terminate
    } else if (state->current_lvl < state->termination_lvl) {
      if (verbose_enabled(VerboseModules::splitting)) std::cout << "Trajectory " << state->sink->my_id << " terminated" << std::endl;
      break;
    }
  }

  // write the results in the shared sink->stats object
  state->sink->write_results();

  return;
}

// DPR requires the subsets to be in increasing order of splitting factors.
void DPR_reordering(StateSplitting *state) {
  state->sink->reorder_new2old = std::vector<unsigned int>(config->splitting_config->mu.size());
  std::iota(state->sink->reorder_new2old.begin(), state->sink->reorder_new2old.end(), 0);

  state->sink->mu_reorder = std::vector<double>(config->splitting_config->mu);

  // Create the reorder permutation that maps new subsets to the old
  std::sort(state->sink->reorder_new2old.begin(), state->sink->reorder_new2old.end(), [&state](int i, int j) {
      return state->sink->mu_reorder[i] < state->sink->mu_reorder[j];
  });

  // Sort the splitting factors
  std::sort(state->sink->mu_reorder.begin(), state->sink->mu_reorder.end());

  // Create the inverse reorder permutation and normalize each permuted splitting factor
  // with the smallest (first) value
  state->sink->reorder_old2new = std::vector<unsigned int>(state->sink->reorder_new2old.size(), 0);
  double mu0 = state->sink->mu_reorder[0];
  for (unsigned int i = 0; i < state->sink->reorder_new2old.size(); i++) {
    state->sink->reorder_old2new[state->sink->reorder_new2old[i]] = i;
    state->sink->mu_reorder[i] /= mu0;
  }

  // Update the initial level based on the reordering, as the initial empty state
  // might no longer correspond to the first subset
  state->current_lvl = state->sink->reorder_old2new[state->current_lvl];
}

// This function implements the iterative method described in Akyamac 1999. In short terms, we start with unit splitting factors (mu = 1)
// and run our DPR-based splitting method for a few samples. With the results mu is updated based on the estimated probability that the
// corresponding subset is visited. This is then repeated for a few iterations, and will lead to splitting factors that yields probabilities
// of roughly of the same magnitude for visiting each subset at steady-state.
SplittingAutotuneStatistics* DPR_autotune_iterative(StateSplitting *state) {

  SplittingAutotuneStatistics *autotune_stats = new SplittingAutotuneStatistics();

  const unsigned int N = config->splitting_config->autotune_max_subsets;
  const unsigned int hmin = config->splitting_config->autotune_samples * config->splitting_config->autotune_hmin_frac;

  // Allow an intial mu vector from config file, otherwise 1.0 vector (set when reading config)
  autotune_stats->mu_itrs.push_back(config->splitting_config->mu);

  std::cout << "Starting autotuning..." << std::endl;

  std::vector<unsigned int> occs;
  std::vector<double> probs;
  std::vector<double> probs_weighted;
  std::vector<double> mu;

  for (unsigned int i = 0; i < config->splitting_config->autotune_max_itrs; i++) {

    StateSplitting *base_state = state_clone(state);
    base_state->sink->initialize_stats();

    DPR_reordering(base_state);
    splitting_DPR(base_state, true);

    occs = std::vector<unsigned int>(N, 0);
    probs = std::vector<double>(N, 0.0);
    probs_weighted = std::vector<double>(N, 0.0);
    mu = std::vector<double>(N, 0.0);

    unsigned int occs_sum = 0;
    double probs_weighted_sum = 0.0;
    unsigned int max_subset_occs = 0;
    for (unsigned int j = 0; j < N; j++) {
      if (base_state->sink->get_stats()->total_IF_values.count(j) > 0) {
        occs[j] = base_state->sink->get_stats()->total_IF_values[j];
        probs_weighted[j] = occs[j] / config->splitting_config->mu[j];

        occs_sum += occs[j];
        probs_weighted_sum += probs_weighted[j];
        // Find highest subset that have enough samples
        if (occs[j] >= hmin) {
          max_subset_occs = j;
        }
      }
    }

    for (unsigned int j = 0; j < N; j++) {
      probs[j] = (double) occs[j] / occs_sum;
      probs_weighted[j] /= (probs_weighted_sum * max_subset_occs / N); // only share probability ratio up to the highest visited subset 
    }

    double pmin = 1.0;
    for (unsigned int j = 0; j < N; j++) {
      if (occs[j] >= hmin && probs_weighted[j] < pmin) {
        pmin = probs_weighted[j];
      }
    }

    double mu_min = 1 / pmin;
    for (unsigned int j = 0; j < N; j++) {
      if (occs[j] >= hmin && j <= max_subset_occs) {
        mu[j] = 1 / probs_weighted[j];
      } else {
        if (mu[j] < config->splitting_config->mu[j] || j > max_subset_occs) {
          // Do not allow mu to go below current if not enough samples
          mu[j] = config->splitting_config->mu[j];
        } else {
          mu[j] = 1 / pmin;
        }
      }

      if (mu_min > mu[j]){
        mu_min = mu[j];
      }
    }

    for (unsigned int j = 0; j < N; j++) {
      mu[j] /= mu_min;
    }

    std::cout << "\tIteration " << i+1 << " complete" << std::endl;

    state_delete(base_state);

    autotune_stats->mu_itrs.push_back(mu);
    autotune_stats->occs.push_back(occs);
    autotune_stats->probs.push_back(probs);
    autotune_stats->probs_weighted.push_back(probs_weighted);
    config->splitting_config->mu = autotune_stats->mu_itrs.back();

    std::cout << "Autotune mu[" << config->splitting_config->mu.size() << "]: ";
    double prev = 1.0;
    for (unsigned int i = 0; i < config->splitting_config->mu.size(); i++) {
      std::cout << config->splitting_config->mu[i] << "(" << config->splitting_config->mu[i] / prev << ") " << probs[i] << ", ";
      prev = config->splitting_config->mu[i];
    }
    std::cout << std::endl;


    // if (occs[N-1] > hmin) {
    //   std::cout << "\tReached early stop " << occs[N-1] << " > " << hmin << std::endl;
    //   return autotune_stats;
    // }
  }
  std::cout << "\tReached max iterations" << std::endl;
  return autotune_stats;
}

// This function implements ann iterative method to find a geometrically increasing splitting factor. In short terms, we start with unit splitting factors (mu = 1)
// or config supplied splitting factors. Then we estimate the probability that the corresponding subset is visited,
// and run our DPR-based splitting method for a few samples. With the results mu is updated based on the estimated probability that the
// walking towards higher or lower geometrically increasing splitting factor. This is then repeated for a few iterations, and will lead to splitting factors that yields probabilities
// of roughly of the same magnitude for visiting each subset at steady-state.
SplittingAutotuneStatistics* DPR_autotune_iterative_geometric(StateSplitting *state) {

  SplittingAutotuneStatistics *autotune_stats = new SplittingAutotuneStatistics();

  const unsigned int N = config->splitting_config->autotune_max_subsets;
  const unsigned int hmin = config->splitting_config->autotune_samples * config->splitting_config->autotune_hmin_frac;

  // Allow an intial mu vector from config file, otherwise 1.0 vector (set when reading config)
  autotune_stats->mu_itrs.push_back(config->splitting_config->mu);

  std::cout << "Starting autotuning..." << std::endl;

  std::vector<unsigned int> occs;
  std::vector<double> probs;
  std::vector<double> mu;
  double prob_center = 0.0;
  double mu_scale = 0.0;
  double step_factor = 0.2; // +/- 20%
  bool direction = true; // true: increase, false: decrease
  bool scaling = true; // true: scale, false: do not scale
  unsigned int samples = config->splitting_config->autotune_samples;

  for (unsigned int i = 0; i < config->splitting_config->autotune_max_itrs; i++) {

    StateSplitting *base_state = state_clone(state);
    base_state->sink->initialize_stats();

    DPR_reordering(base_state);
    splitting_DPR(base_state, true);

    config->splitting_config->autotune_samples += samples; // increase number of samples for each iteration
    occs = std::vector<unsigned int>(N, 0);
    probs = std::vector<double>(N, 0.0);
    mu = std::vector<double>(N, 0.0);
    prob_center = 0.0;

    unsigned int occs_sum = 0;
    unsigned int max_subset_occs = 0;
    for (unsigned int j = 0; j < N; j++) {
      if (base_state->sink->get_stats()->total_IF_values.count(j) > 0) {
        occs[j] = base_state->sink->get_stats()->total_IF_values[j];

        occs_sum += occs[j];
        // Find highest subset that have enough samples
        if (occs[j] >= hmin) {
          max_subset_occs = j;
        }
      }
    }

    for (unsigned int j = 0; j < N; j++) {
      probs[j] = (double) occs[j] / occs_sum;
      // Calculate the center of mass of the probability distribution of the subsets and scale to 0-1.
      prob_center += probs[j] * (double) j / (double) N;
    }
    std::cout << std::endl;

    // Lower the step factor when the mu update jumps over and i.e. change direction 
    if (prob_center > 0.5) {
      if (direction) {
        step_factor *= 0.75;
      } else {
        // when lowering mu twice in a row, lower the scaling factor
        config->splitting_config->if_scale *= 0.75;
        if (config->splitting_config->if_scale < 1.0) {
          config->splitting_config->if_scale = 1.0;
        }
      }
      direction = false;
    } else {
      if (!direction) {
        step_factor *= 0.75;
      }
      direction = true;
    }

    // calculate the factor to compensate for the center of mass, limit to step factor
    prob_center = 1.0 + step_factor - prob_center * step_factor * 2.0;

    // make sure to scale IF function properly
    if (scaling) {
      if (max_subset_occs < N * 0.25) {
        config->splitting_config->if_scale *= 3.0;
        prob_center = 1.0;  // don't make large changes on both
      } else if (max_subset_occs < N * 0.5) {
        config->splitting_config->if_scale *= 1.5;
      } else if (max_subset_occs < N * 0.85) {
        config->splitting_config->if_scale *= 1.05;
        scaling = false;  // don't scale anymore, since we cover most of the subsets even with the few samples in autotune
      }
    }

    mu_scale = prob_center;
    for (unsigned int j = 0; j < N; j++) {
      mu[j] = config->splitting_config->mu[j] * mu_scale;
      if (mu[j] < 1.0) {
        mu[j] = 1.0;
      }
      mu_scale *= prob_center;
      // std::cout << "(" << mu[j] << ", " << config->splitting_config->mu[j] << ", " << mu_scale << "), ";
    }
    // std::cout << std::endl;

    std::cout << "\tIteration " << i+1 << " complete," << "IF scale: " << config->splitting_config->if_scale << ", mu " << mu[1] / mu[0] 
              << ", step " << prob_center << ", max subset " << max_subset_occs << std::endl;

    state_delete(base_state);

    autotune_stats->mu_itrs.push_back(mu);
    autotune_stats->occs.push_back(occs);
    autotune_stats->probs.push_back(probs);
    autotune_stats->probs_weighted.push_back(std::vector<double>(N, 0.0));
    config->splitting_config->mu = autotune_stats->mu_itrs.back();

    // std::cout << "Autotune mu[" << config->splitting_config->mu.size() << "]: ";
    // double prev = 1.0;
    // for (unsigned int i = 0; i < config->splitting_config->mu.size(); i++) {
    //   std::cout << config->splitting_config->mu[i] << "(" << config->splitting_config->mu[i] / prev << ") " << probs[i] << ", ";
    //   prev = config->splitting_config->mu[i];
    // }
    // std::cout << std::endl;
  }
  std::cout << "\tReached max iterations" << std::endl;
  return autotune_stats;
}
