/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <iomanip>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <dirent.h>
#include <sys/stat.h>
#include <random>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <errno.h>
#include <map>
#include <unordered_map>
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
#include "method_restart.hh"
#include "method_dpr.hh"
#include "splitting.hh"

void run_splitting(EventList *eventlist, std::vector<Queue *> q, Sink *sink, std::vector<Split *> splits, std::vector<StateSync *> statesyncs, std::vector<Source *> sources, std::vector<Join *> joins)
{
  StateSplitting state = StateSplitting {
    .current_lvl = 0,
    .termination_lvl = 0,
    .q = q,
    .elp = eventlist,
    .sink = static_cast<SinkSplitting*>(sink),
    .splits = splits,
    .statesyncs = statesyncs,
    .sources = sources,
    .joins = joins
  };
  state.sink->my_id = global_identifiers++;

  std::cout << "Running splitting\n";
  if (config->splitting_config->splitting_method == SplittingMethod::RESTART) {

    if (config->splitting_config->autotune) {
      std::cerr << "No autotune implemented for splitting method RESTART" << std::endl;
      exit(1);
    }

    state.sink->initialize_stats();
    splitting_RESTART(&state);

  } else if (config->splitting_config->splitting_method == SplittingMethod::DPR) {
   
    if (config->splitting_config->autotune) {
      SplittingAutotuneStatistics *autotune_stats = DPR_autotune_iterative_geometric(&state);
      std::cout << "Autotune mu[" << config->splitting_config->mu.size() << "]: ";
      double prev = 1.0;
      for (unsigned int i = 0; i < config->splitting_config->mu.size(); i++) {
        std::cout << config->splitting_config->mu[i] << "(" << config->splitting_config->mu[i] / prev << "), ";
        prev = config->splitting_config->mu[i];
      }
      std::cout << std::endl;
      state.sink->initialize_stats();
      state.sink->get_stats()->autotune_stats = autotune_stats;
    } else {
      state.sink->initialize_stats();
    }

    DPR_reordering(&state);

    splitting_DPR(&state);

  }

}

void trim_string(std::string* str) {
  str->erase(std::remove(str->begin(), str->end(), ' '), str->end());
  str->erase(std::remove(str->begin(), str->end(), '\n'), str->end());
  str->erase(std::remove(str->begin(), str->end(), '\r'), str->end());
}

template <typename T>
std::vector<T> parseStringToVector(std::string str) {
  // Remove the brackets
  std::string trimmedStr = str.substr(1, str.size() - 2);

  std::stringstream ss(trimmedStr);
  std::vector<T> result;
  std::string item;

  while (std::getline(ss, item, ',')) {
    std::stringstream converter(item);
    T val;
    converter >> val;
    result.push_back(val);
  }

  return result;
}

std::string parseColor(std::string val) {
        std::string color;
        if (val == "red") {
          color = "\033[41;37m";
        } else if (val == "green") {
          color = "\033[42;30m";
        } else if (val == "yellow") {
          color = "\033[43;30m";
        } else if (val == "blue") {
          color = "\033[44;37m";
        } else if (val == "magenta") {
          color = "\033[45;37m";
        } else if (val == "cyan") {
          color = "\033[46;30m";
        } else if (val == "black") {
          color = "\033[40;37m";
        } else if (val == "white") {
          color = "\033[107;30m";
        } else {
          color = "";
        }
        return color;
}

// Parameter <type> (default) # comment
// splitting_method <string> (RESTART) # Can be either RESTART or DPR.
// splits <list[unsigned int]> # RESTART parameter, the number of splits performed at each level crossing. Should be of the same length as levels.
// levels <list[unsigned int]> # RESTART parameter, the levels of the importance function. Should be of the same length as splits.
// splitting_factors <list[double]> # DPR parameter, the oversampling of each subset. The number of subsets is the same as the length of this vector.
// splitting_factors_geometric <tuple[double, unsigned int]> # DPR parameter, a list [a, N] that creates a splitting_factor of length N where element i has splitting factor a^i.
// autotune <bool> (false) # whether to use autotuning, only implemented for DPR.
// autotune_max_subsets <unsigned int> (30) # The maximum number of subsets to use when autotuning.
// autotune_samples <unsigned int> (10000) # The samples used for the explorative subset analysis when autotuning.
// autotune_max_itrs <unsigned int> (5) # The maximum number of iterations when autotuning.
// autotune_hmin_frac <double> (0.01) # The fraction of samples required for a subset splitting factor to be updated in each iteration.
SplittingConf* read_splitting_config(std::string filename, bool silent) {

  if (!silent) std::cout << "#Parsing splitting config " << filename << std::endl;

  SplittingConf* splitting_config = new SplittingConf();

  std::ifstream config_file(filename);

  if (!config_file.is_open()) {
    std::cerr << "Error opening configuration file: " << filename << std::endl;
    exit(1);
  }

  std::string splitting_factors_tmp;

  std::string line;
  while (std::getline(config_file, line)) {

    trim_string(&line);

    // skip empty or only comment lines
    if (line.empty() || line.substr(0, 1) == "#") continue;

    size_t equal_pos = line.find("=");
    if (equal_pos != std::string::npos) {

      std::string key = line.substr(0, equal_pos);
      std::string val = line.substr(equal_pos+1);

      size_t comment_start = val.find("#");
      if (comment_start != std::string::npos) {
        val = val.substr(0, comment_start);
      }

      if (key == "splits") {
        splitting_config->splits = parseStringToVector<unsigned int>(val);
      } else if (key == "levels") {
        splitting_config->levels = parseStringToVector<unsigned int>(val);
      } else if (key == "splitting_factors") {
        splitting_config->mu = parseStringToVector<double>(val);
      } else if (key == "splitting_factors_geometric") {
        std::vector<double> params = parseStringToVector<double>(val);
        splitting_config->mu = std::vector<double>(params[1], 1.0);
        for (unsigned int i = 1; i < params[1]; i++) {
          splitting_config->mu[i] = splitting_config->mu[i-1] * params[0];
        }
      } else if (key == "splitting_method") {
        if (val == "RESTART") {
          splitting_config->splitting_method = SplittingMethod::RESTART;
          splitting_config->mu = std::vector<double>();
        } else if (val == "DPR") {
          splitting_config->splitting_method = SplittingMethod::DPR;
          splitting_config->splits = std::vector<unsigned int>();
          splitting_config->levels = std::vector<unsigned int>();
        } else {
          std::cerr << "option splitting_method must be either \"RESTART\" or \"DPR\" not \"" << val << "\"" << std::endl;
          exit(1);
        }
      } else if (key == "autotune" && val == "true") {
        splitting_config->autotune = true;
      } else if (key == "autotune_max_subsets") {
        splitting_config->autotune_max_subsets = std::stoul(val);
      } else if (key == "autotune_samples") {
        splitting_config->autotune_samples = std::stoul(val);
      } else if (key == "autotune_max_itrs") {
        splitting_config->autotune_max_itrs = std::stoul(val);
      } else if (key == "autotune_hmin_frac") {
        splitting_config->autotune_hmin_frac = std::stod(val);
        if (splitting_config->autotune_hmin_frac <= 0 || splitting_config->autotune_hmin_frac >= 1) {
          std::cerr << "option autotune_hmin_frac must lie within (0, 1), not " << splitting_config->autotune_hmin_frac << std::endl;
          exit(1);
        }
      } else if (key == "if_value_type") {
        if (val == "sum") {
          splitting_config->if_value_type = IF_ValueType::sum;
        } else if (val == "min_mean") {
          splitting_config->if_value_type = IF_ValueType::min_mean;
        } else {
          std::cerr << "option if_value_type must be either \"sum\" or \"min_mean\" not \"" << val << "\"" << std::endl;
          exit(1);
        }
      } else if (key == "if_scale") {
        splitting_config->if_scale = std::stod(val);
      } else if (key == "if_fault_weight") {
        splitting_config->if_fault_weight = std::stod(val);
      } else if (key == "max_splits") {
        splitting_config->max_splits = std::stoul(val);
      } else if (key == "color_low") {
        splitting_config->color_low = parseColor(val);
      } else if (key == "color_high") {
        splitting_config->color_high = parseColor(val);
      } else {
        std::cerr << "option \"" << key << "\" not available" << std::endl;
        exit(1);
      }

      if (!silent) std::cout << "#\tparsed " << key << ": " << val << std::endl;
    }

  }
  config_file.close();

  if (splitting_config->splitting_method == SplittingMethod::RESTART) {
    if (splitting_config->autotune) {
      splitting_config->splits = std::vector<unsigned int>(splitting_config->nbr_of_subsets-1, 1);
      splitting_config->levels = std::vector<unsigned int>(splitting_config->nbr_of_subsets-1, 1);
    } else {
      if (splitting_config->splits.empty() || splitting_config->levels.empty()) {
        std::cerr << "splits and levels must be defined for splitting_method = RESTART" << std::endl;
        exit(1);
      } else if (splitting_config->splits.size() != splitting_config->levels.size()) {
        std::cerr << "splits and levels must be of same size" << std::endl;
        exit(1);
      }

      splitting_config->nbr_of_subsets = splitting_config->splits.size() + 1; // Subsets are nbr of levels + 1
    }
  } else if (splitting_config->splitting_method == SplittingMethod::DPR) {
    if (splitting_config->autotune && splitting_config->mu.empty()) {
      splitting_config->nbr_of_subsets = splitting_config->autotune_max_subsets;
      splitting_config->mu = std::vector<double>(splitting_config->nbr_of_subsets, 1.0);
    } else {
      splitting_config->nbr_of_subsets = splitting_config->mu.size();
      if (splitting_config->autotune && splitting_config->mu.size() != splitting_config->autotune_max_subsets) {
        std::cerr << "autotune max subsets set to " << splitting_config->mu.size() << " since intial mu vector is set" << std::endl;
        exit(1);
      }
      splitting_config->autotune_max_subsets = splitting_config->mu.size();
    }
  }

  return splitting_config;
}
