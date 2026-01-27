/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <vector>
#include <unistd.h>
#include <map>
#include <iostream>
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

unsigned int global_identifiers = 0;

void SinkSplitting::add_if_value(unsigned int val) {
  if (IF_values.count(val) == 0) {
    IF_values[val] = 0;
  }
  IF_values[val] += 1;
}

void SinkSplitting::arrival(sim_time time, Packet *p) {

  sim_time r;

  r = p->response_time(time);

  delete p;

  if (counts_per_lvl.count(r) == 0) {
    counts_per_lvl[r] = std::vector<unsigned int>(nbr_of_subsets, 0);
  }
  counts_per_lvl[r][current_lvl] += 1;
  stats->total_samples += 1;
}

void SinkSplitting::reset_count() {
  counts_per_lvl.clear();
  IF_values.clear();
}

void SinkSplitting::write_results()
{
  // If we run DPR, we have to revert any potentially introduced reordering
  if (stats && config->splitting_config->splitting_method == SplittingMethod::RESTART) {
    stats->samples[my_id] = 0;
    stats->nbr_of_splits += 1;

    for (const auto& pair : counts_per_lvl) {
      for (unsigned int i = 0; i < nbr_of_subsets; i++) {
        stats->samples[my_id] += pair.second[i];
      }

      if (stats->rt_per_lvl.count(pair.first) == 0) {
        stats->rt_per_lvl[pair.first] = std::vector<unsigned int>(nbr_of_subsets, 0);
      }

      for (unsigned int i = 0; i < nbr_of_subsets; i++) {
        stats->rt_per_lvl[pair.first][i] += pair.second[i];
      }
    }

    for (const auto& pair : IF_values) {
      if (stats->total_IF_values.count(pair.first) == 0) {
        stats->total_IF_values[pair.first] = pair.second;
      } else {
        stats->total_IF_values[pair.first] += pair.second;
      }
      stats->total_events += pair.second;
    }
  } else if (stats && config->splitting_config->splitting_method == SplittingMethod::DPR) {
    stats->samples[my_id] = 0;
    stats->nbr_of_splits += 1;

    for (const auto& pair : counts_per_lvl) {
      for (unsigned int i = 0; i < nbr_of_subsets; i++) {
        stats->samples[my_id] += pair.second[i];
      }

      if (stats->rt_per_lvl.count(pair.first) == 0) {
        stats->rt_per_lvl[pair.first] = std::vector<unsigned int>(nbr_of_subsets, 0);
      }

      for (unsigned int i = 0; i < nbr_of_subsets; i++) {
        stats->rt_per_lvl[pair.first][reorder_new2old[i]] += pair.second[i];
      }
    }

    for (const auto& pair : IF_values) {
      if (stats->total_IF_values.count(pair.first) == 0) {
        stats->total_IF_values[reorder_new2old[pair.first]] = pair.second;
      } else {
        stats->total_IF_values[reorder_new2old[pair.first]] += pair.second;
      }
      stats->total_events += pair.second;
    }
  }
}

void SinkSplitting::_calculate_stats(void) {

  if (verbose_enabled(VerboseModules::splitting)) std::cout << "Estimating percentiles" << std::endl;

  // create Rprod
  std::vector<double> Rprod;
  if (config->splitting_config->splitting_method == SplittingMethod::RESTART) {
    Rprod = std::vector<double>(nbr_of_subsets);
    Rprod[0] = 1;
    for (unsigned int i = 1; i < nbr_of_subsets; i++) {
      Rprod[i] = Rprod[i-1] * config->splitting_config->splits[i-1];
    }
  } else if (config->splitting_config->splitting_method == SplittingMethod::DPR) {
    Rprod = std::vector<double>(config->splitting_config->mu);
    for (unsigned int i = 0; i < nbr_of_subsets; i++) {
      Rprod[i] /= config->splitting_config->mu[0];
    }
  }

  // get data points
  stats->rt_total_per_lvl = std::vector<unsigned int>(nbr_of_subsets, 0);
  for (const auto& pair : stats->rt_per_lvl) {
    // std::cout << pair.first << std::endl;
    stats->data_points.push_back(pair.first);
    for (unsigned int i = 0; i < nbr_of_subsets; i++) {
      stats->rt_total_per_lvl[i] += pair.second[i];
    }
  }

  stats->counts = std::vector<unsigned int>(stats->data_points.size(), 0);
  stats->pmf_values = std::vector<double>(stats->data_points.size(), 0);
  stats->cdf_values = std::vector<double>(stats->data_points.size(), 0);
  stats->samples_in_orig = stats->samples[my_id];

  std::vector<double> weights(stats->data_points.size(), 0.0);
  double total_weights = 0.0;
  unsigned int dp;
  std::vector<unsigned int> per_lvl_in_at;
  for (unsigned int j = 0; j < stats->data_points.size(); j++) {
    for (unsigned int i = 0; i < nbr_of_subsets; i++) {
      stats->counts[j] += stats->rt_per_lvl[stats->data_points[j]][i];
      
      dp = stats->data_points[j];
      if (config->splitting_config->autotune_include_data) {
        // Include autotuning results
        for (unsigned int k = 0; k < stats->autotune_stats->occs.size(); k++) {
          per_lvl_in_at = stats->autotune_stats->rt_per_lvl[k][dp];
          if (per_lvl_in_at.size() != 0) {
            weights[j] += stats->autotune_stats->rt_per_lvl[k][dp][i] / stats->autotune_stats->mu_itrs[k][i];
          }
        } 
      }
      weights[j] += stats->rt_per_lvl[dp][i] / Rprod[i];
    }
    total_weights += weights[j];
  }

  double cumulative_weights = 0.0;
  for (unsigned int j = 0; j < stats->data_points.size(); j++) {
    cumulative_weights += weights[j];
    stats->cdf_values[j] = cumulative_weights / total_weights;
    if (j == 0) {
      stats->pmf_values[j] = stats->cdf_values[j];
    } else {
      stats->pmf_values[j] = stats->cdf_values[j] - stats->cdf_values[j-1];
    }
  }
}

void SinkSplitting::print(void) {

  _calculate_stats();

  std::cout << "#Received " << stats->total_samples << " packets (" <<  stats->samples[my_id] << " orig sim), over " << stats->nbr_of_splits << " splits" << std::endl;

  std::cout << "#Response time counts per subset:" << std::endl;
  std::cout << std::setw(10) << "rt/subset";
  for (unsigned int i = 0; i < nbr_of_subsets; i++) {
    std::cout << std::setw(8) << i;
  }
  std::cout << std::endl;

  for (const auto& pair : stats->rt_per_lvl) {
    std::cout << std::setw(10) << pair.first;
    for (unsigned int i = 0; i < nbr_of_subsets; i++) {
      if (pair.second[i] > 20) {
        std::cout << config->splitting_config->color_high << std::setw(8) << pair.second[i] << "\033[0m";
      } else if (pair.second[i] <= 20 && pair.second[i] > 0) {
        std::cout << config->splitting_config->color_low << std::setw(8) << pair.second[i] << "\033[0m";
      } else {
        std::cout << std::setw(8) << pair.second[i];
      }
    }
    std::cout << std::endl;
  }

  std::cout << "#Distribution of rt samples per level" << std::endl;
  std::cout << "Rt\tCount\tPerc" << std::endl;
  for (unsigned int i = 0; i < nbr_of_subsets; i++) {
    std::cout << i << "\t" << stats->rt_total_per_lvl[i] << "\t" << std::setprecision(12) << double(stats->rt_total_per_lvl[i]) / stats->total_samples << std::endl;
  }

  std::cout << "#Importance function values:" << std::endl;
  std::cout << "Val\tCount\tPerc" << std::endl;
  for (const auto& pair : stats->total_IF_values) {
    std::cout << pair.first << "\t" << pair.second << "\t" << std::setprecision(12) << double(pair.second) / stats->total_events << std::endl;
  }

  std::cout << "#Response times CDF:" << std::endl;
  for (unsigned int i = 0; i < stats->data_points.size(); i++) {
      std::cout << stats->data_points[i] << " " << std::fixed << std::setprecision(12) << stats->pmf_values[i] << " " << std::fixed << std::setprecision(12) << stats->cdf_values[i] << std::endl;
  }

}

void SinkSplitting::set_current_lvl(unsigned int lvl) {
  current_lvl = lvl;
}

void SinkSplitting::write_cdf(std::string cdf_dump_path) {

  if (!stats) {
    _calculate_stats();
  }

  std::vector<unsigned int> sortedSamples;
  for (const auto& pair : stats->samples) {
    sortedSamples.push_back(pair.second);
  }

  std::sort(sortedSamples.begin(), sortedSamples.end(), [](unsigned int a, unsigned int b) {
    return a > b;
  });

  std::string data_points_str = "[";
  std::string counts_str = "[";
  std::stringstream pmf_values_stream;
  std::stringstream cdf_values_stream;

  pmf_values_stream << "[";
  cdf_values_stream << "[";

  std::string delimiter = ",";
  for (unsigned int i = 0; i < stats->data_points.size(); i++) {
    if (i == stats->data_points.size() - 1) {
      delimiter = "]";
    }
    data_points_str += std::to_string(stats->data_points[i]) + delimiter;
    counts_str += std::to_string(stats->counts[i]) + delimiter;
    pmf_values_stream << std::fixed << std::setprecision(12) << stats->pmf_values[i] << delimiter;
    cdf_values_stream << std::fixed << std::setprecision(12) << stats->cdf_values[i] << delimiter;
  }

  std::ofstream cdf_file(cdf_dump_path + ".json");
  if (!cdf_file.is_open()) {
    std::cerr << "Could not open cdf dump file: " << cdf_dump_path + ".json" << std::endl;
    exit(1);
  }

  cdf_file << "{" << std::endl;
  cdf_file << "\t\"data_points\": " + data_points_str + "," << std::endl;
  cdf_file << "\t\"counts\": " + counts_str + "," << std::endl;
  cdf_file << "\t\"pmf_values\": " + pmf_values_stream.str() + "," << std::endl;
  cdf_file << "\t\"cdf_values\": " + cdf_values_stream.str() + "," << std::endl;
  cdf_file << "\t\"samples\": [";
  for (unsigned int i = 0; i < stats->nbr_of_splits; i++) {
    if (i == stats->nbr_of_splits - 1) {
      cdf_file << sortedSamples[i] << "]," << std::endl;
    } else {
      cdf_file << sortedSamples[i] << ",";
    }
  }
  cdf_file << "\t\"rt_per_lvl\": {" << std::endl;
  auto iter_rpl = stats->rt_per_lvl.begin();
  auto end_rpl = stats->rt_per_lvl.end();
  for (; iter_rpl != end_rpl; ++iter_rpl) {
    cdf_file << "\t\t\"" << iter_rpl->first << "\": [";
    for (unsigned int i = 0; i < nbr_of_subsets; i++) {
      if (i == nbr_of_subsets - 1) {
        cdf_file << iter_rpl->second[i] << "]";
      } else {
        cdf_file << iter_rpl->second[i] << ",";
      }
    }
    if (std::next(iter_rpl) != end_rpl) {
      cdf_file << "," << std::endl;
    } else {
      cdf_file << std::endl;
    }
  }
  cdf_file << "\t}," << std::endl;
  cdf_file << "\t\"rt_total_per_lvl\": [";
  for (unsigned int i = 0; i < nbr_of_subsets; i++) {
    if (i == nbr_of_subsets - 1) {
      cdf_file << stats->rt_total_per_lvl[i] << "]," << std::endl;
    } else {
      cdf_file << stats->rt_total_per_lvl[i] << ",";
    }
  }
  cdf_file << "\t\"total_IF_values\": {" << std::endl;
  auto iter_tiv = stats->total_IF_values.begin();
  auto end_tiv = stats->total_IF_values.end();
  for (; iter_tiv != end_tiv; ++iter_tiv) {
    cdf_file << "\t\t\"" << iter_tiv->first << "\": " << iter_tiv->second;

    if (std::next(iter_tiv) != end_tiv) {
      cdf_file << "," << std::endl;
    } else {
      cdf_file << std::endl;
    }
  }
  cdf_file << "\t}," << std::endl;
  cdf_file << "\t\"total_samples\": " << stats->total_samples << "," << std::endl;
  cdf_file << "\t\"samples_in_orig\": " << stats->samples_in_orig << "," << std::endl;
  cdf_file << "\t\"total_events\": " << stats->total_events << "," << std::endl;
  cdf_file << "\t\"nbr_of_splits\": " << stats->nbr_of_splits << "," << std::endl;
  if (stats->autotune_stats) {
    cdf_file << "\t\"autotune_stats\": {" << std::endl;
    cdf_file << "\t\t\"mu_itrs\": [";
    for (unsigned int i = 0; i < stats->autotune_stats->mu_itrs.size(); i++) {
      cdf_file << "[";
      for (unsigned int j = 0; j < stats->autotune_stats->mu_itrs[i].size(); j++) {
        cdf_file << std::fixed << std::setprecision(12) << stats->autotune_stats->mu_itrs[i][j];
        if (j < stats->autotune_stats->mu_itrs[i].size() - 1) cdf_file << ",";
      }
      cdf_file << "]";
      if (i < stats->autotune_stats->mu_itrs.size() - 1) cdf_file << ",";
    }
    cdf_file << "]," << std::endl;
    cdf_file << "\t\t\"occs\": [";
    for (unsigned int i = 0; i < stats->autotune_stats->occs.size(); i++) {
      cdf_file << "[";
      for (unsigned int j = 0; j < stats->autotune_stats->occs[i].size(); j++) {
        cdf_file << stats->autotune_stats->occs[i][j];
        if (j < stats->autotune_stats->occs[i].size() - 1) cdf_file << ",";
      }
      cdf_file << "]";
      if (i < stats->autotune_stats->occs.size() - 1) cdf_file << ",";
    }
    cdf_file << "]," << std::endl;
    cdf_file << "\t\t\"probs\": [";
    for (unsigned int i = 0; i < stats->autotune_stats->probs.size(); i++) {
      cdf_file << "[";
      for (unsigned int j = 0; j < stats->autotune_stats->probs[i].size(); j++) {
        cdf_file << std::fixed << std::setprecision(12) << stats->autotune_stats->probs[i][j];
        if (j < stats->autotune_stats->probs[i].size() - 1) cdf_file << ",";
      }
      cdf_file << "]";
      if (i < stats->autotune_stats->probs.size() - 1) cdf_file << ",";
    }
    cdf_file << "]," << std::endl;
    cdf_file << "\t\t\"occs_baseline\": [";
    for (unsigned int i = 0; i < stats->autotune_stats->occs_baseline.size(); i++) {
      cdf_file << "[";
      for (unsigned int j = 0; j < stats->autotune_stats->occs_baseline[i].size(); j++) {
        cdf_file << std::fixed << std::setprecision(12) << stats->autotune_stats->occs_baseline[i][j];
        if (j < stats->autotune_stats->occs_baseline[i].size() - 1) cdf_file << ",";
      }
      cdf_file << "]";
      if (i < stats->autotune_stats->occs_baseline.size() - 1) cdf_file << ",";
    }
    cdf_file << "]," << std::endl;
    cdf_file << "\t\t\"probs_baseline\": [";
    for (unsigned int i = 0; i < stats->autotune_stats->probs_baseline.size(); i++) {
      cdf_file << "[";
      for (unsigned int j = 0; j < stats->autotune_stats->probs_baseline[i].size(); j++) {
        cdf_file << std::fixed << std::setprecision(12) << stats->autotune_stats->probs_baseline[i][j];
        if (j < stats->autotune_stats->probs_baseline[i].size() - 1) cdf_file << ",";
      }
      cdf_file << "]";
      if (i < stats->autotune_stats->probs_baseline.size() - 1) cdf_file << ",";
    }
    cdf_file << "]," << std::endl;
    cdf_file << "\t\t\"extra\": [";
    for (unsigned int i = 0; i < stats->autotune_stats->extra.size(); i++) {
      cdf_file << "[";
      for (unsigned int j = 0; j < stats->autotune_stats->extra[i].size(); j++) {
        cdf_file << std::fixed << std::setprecision(12) << stats->autotune_stats->extra[i][j];
        if (j < stats->autotune_stats->extra[i].size() - 1) cdf_file << ",";
      }
      cdf_file << "]";
      if (i < stats->autotune_stats->extra.size() - 1) cdf_file << ",";
    }
    cdf_file << "]" << std::endl;
    cdf_file << "\t}" << std::endl;
  } else {
    cdf_file << "\t\"autotune_stats\": null" << std::endl;
  }
  cdf_file << "}" << std::endl;

  cdf_file.close();
}

ClonableObject *SinkSplitting::clone(ObjectCache *cache)
{
  SinkSplitting *res = new SinkSplitting(global_identifiers++, config->t_max);

  cache->insert(this, res);

  // if (stats == nullptr) {
  //   stats = new SplittingRunStatistics();
  // }
  res->stats = stats;

  res->mu_reorder = mu_reorder;
  res->reorder_new2old = reorder_new2old;
  res->reorder_old2new = reorder_old2new;

  res->current_lvl = current_lvl;
  // res->nbr_of_subsets = nbr_of_subsets;		Not needed... This is const!
  // res->counts_per_lvl = counts_per_lvl;	Not needed... This is going to be reset
  // res->IF_values = IF_values;		Not needed... This is going to be reset

  res->cnt = cnt;
  res->d = d;

  return res;
}

void SinkSplitting::initialize_stats(void) {
  if (stats == nullptr) {
    stats = new SplittingRunStatistics();
  }
}

SplittingRunStatistics* SinkSplitting::get_stats(void) {
  return stats;
}
