/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef __COMMON_HH__
#define __COMMON_HH__
#include <set>
#include <fstream>
#include <vector>

enum ImportanceFunction {
  ql_sum, ql_mean_weighted, pot_max
};

enum SplittingMethod {
  DPR, RESTART
};

enum AutotuneMethod {
  geometric, unconstrained
};

struct SplittingConf {
  std::vector<unsigned int> levels;
  std::vector<unsigned int> splits;
  std::vector<double> mu;
  unsigned int nbr_of_subsets;
  unsigned int max_samples = 0;
  unsigned int max_splits = 0;
  bool autotune = false;
  AutotuneMethod autotune_method = AutotuneMethod::geometric;
  unsigned int autotune_max_subsets = 30;
  unsigned int autotune_samples = 10000;
  unsigned int autotune_max_itrs = 5;
  bool autotune_include_data = false;
  bool autotune_break_early = true;
  double autotune_hmin_frac = 0.01;
  std::vector<double> autotune_spatial_smoothing_kernel = {0.2, 0.2, 0.2, 0.2, 0.2};
  double autotune_temporal_smoothing_alpha = 1.0;
  SplittingMethod splitting_method = SplittingMethod::DPR;
  std::string splitting_dir = "./splitting_extra";
  ImportanceFunction importance_function = ImportanceFunction::ql_sum;
  IF_ValueAggregationMethod if_value_agg_method = IF_ValueAggregationMethod::sum;
  double if_scale = 1.0;
  double if_fault_weight = 1.0; // Name should be updated when incorporated
  std::string color_low = "";
  std::string color_high = "";
};

struct Config {
    sim_time t_max = 6000 * 1000;
    unsigned int queues_len = 0;
    unsigned int resend_queues_len = 0;
    unsigned int notify = 0;
    bool multiserver = false;
    bool stateful = false;
    bool verbose = false;
    std::set<VerboseModules> verbose_modules;
    int seed = -1;
    double global_pfail = -1.0;
    double global_pheal = -1.0;
    unsigned int state_type = 0;
    unsigned int conf_get_delay = 0;
    unsigned int conf_set_delay = 0;
    unsigned int conf_set_local_delay = 0;
    int conf_forward_delay = -1;
    BalanceType balance_type = BalanceType::rr;
    bool state_fail = false;
    bool splitting = false;
    SplittingConf* splitting_config;
    bool cdf_dump = false;
    std::string cdf_dump_path;
    unsigned int run_and_clone = 0;
};

extern Config *config;

#endif
