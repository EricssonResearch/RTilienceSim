/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <vector>
#include <unordered_map>

extern unsigned int global_identifiers;

struct SplittingAutotuneStatistics {
    std::vector<std::vector<double>> mu_itrs;
    std::vector<std::vector<unsigned int>> occs;
    std::vector<std::vector<double>> probs;
    std::vector<std::vector<double>> occs_baseline;
    std::vector<std::vector<double>> probs_baseline;
    std::vector<std::vector<double>> extra;
    std::vector<std::map<unsigned int, std::vector<unsigned int>>> rt_per_lvl;
};

struct SplittingRunStatistics {
  std::vector<unsigned int> data_points;
  std::vector<double> pmf_values;
  std::vector<double> cdf_values;
  std::vector<unsigned int> counts;
  std::unordered_map<unsigned int, unsigned int> samples;
  std::map<unsigned int, std::vector<unsigned int>> rt_per_lvl;
  std::vector<unsigned int> rt_total_per_lvl;
  std::map<unsigned int, unsigned int> total_IF_values;
  unsigned int total_samples = 0;
  unsigned int samples_in_orig;
  unsigned int total_events = 0;
  unsigned int nbr_of_splits = 0;
  SplittingAutotuneStatistics *autotune_stats;
};

class SinkSplitting : public Sink {
    friend class SinkSplittingTest;

    SplittingRunStatistics *stats;

    unsigned int current_lvl = 0;
    std::unordered_map<sim_time, std::vector<unsigned int>> counts_per_lvl;
    std::map<unsigned int, unsigned int> IF_values;
    std::string results_suffix_counts = "_counts";
    std::string results_suffix_ifvals = "_ifvals";

    void _calculate_stats(void);

  public:
    const unsigned int nbr_of_subsets = config->splitting_config->nbr_of_subsets;

    std::vector<double> mu_reorder;
    std::vector<unsigned int> reorder_old2new;
    std::vector<unsigned int> reorder_new2old;

    unsigned int my_id;

    SinkSplitting(unsigned int id, sim_time max): Sink(max), stats(nullptr), my_id(id) {}
    virtual ~SinkSplitting() {}

    void initialize_stats(void);
    SplittingRunStatistics* get_stats(void);
    void arrival(sim_time time, Packet *p);
    void print(void);
    void reset_count(void);
    void write_results();
    void set_current_lvl(unsigned int lvl);
    void write_cdf(std::string cdf_dump_path);
    void add_if_value(unsigned int val);
    virtual ClonableObject *clone(ObjectCache *c);
};
