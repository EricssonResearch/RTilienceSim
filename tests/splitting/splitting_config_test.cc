/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <cassert>
#include <fstream>
#include <filesystem>

#include "test_utils.hh"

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
#include "statefulqueue.hh"
#include "synchronizedstate.hh"
#include "replicatedqueue.hh"
#include "balancedqueues.hh"
#include "verbose.hh"

#include "common.hh"

#include "splitting.hh"

void create_test_config_file(const std::string& filename, const std::string& content) {
    std::ofstream file(filename);
    file << content;
    file.close();
}

void test_restart_config_parsing() {
    std::string config_content = R"(
splitting_method=RESTART
splits=[2,3,4]
levels=[10,20,30]
color_low=green
color_high=red
)";
    
    create_test_config_file("test_restart.cfg", config_content);
    
    SplittingConf* conf = read_splitting_config("test_restart.cfg", true);
    
    TEST_ASSERT(conf->splitting_method == SplittingMethod::RESTART);
    TEST_ASSERT(conf->splits.size() == 3);
    TEST_ASSERT(conf->splits[0] == 2);
    TEST_ASSERT(conf->splits[1] == 3);
    TEST_ASSERT(conf->splits[2] == 4);
    TEST_ASSERT(conf->levels.size() == 3);
    TEST_ASSERT(conf->levels[0] == 10);
    TEST_ASSERT(conf->levels[1] == 20);
    TEST_ASSERT(conf->levels[2] == 30);
    TEST_ASSERT(conf->nbr_of_subsets == 4);
    
    delete conf;
    std::filesystem::remove("test_restart.cfg");
}

void test_dpr_config_parsing() {
    std::string config_content = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,4.0,8.0]
if_value_agg_method=sum
if_scale=1.5
if_fault_weight=2.0
max_splits=1000
)";
    
    create_test_config_file("test_dpr.cfg", config_content);
    
    SplittingConf* conf = read_splitting_config("test_dpr.cfg", true);
    
    TEST_ASSERT(conf->splitting_method == SplittingMethod::DPR);
    TEST_ASSERT(conf->mu.size() == 4);
    TEST_ASSERT(conf->mu[0] == 1.0);
    TEST_ASSERT(conf->mu[1] == 2.0);
    TEST_ASSERT(conf->mu[2] == 4.0);
    TEST_ASSERT(conf->mu[3] == 8.0);
    TEST_ASSERT(conf->nbr_of_subsets == 4);
    TEST_ASSERT(conf->if_value_agg_method == IF_ValueAggregationMethod::sum);
    TEST_ASSERT(conf->if_scale == 1.5);
    TEST_ASSERT(conf->if_fault_weight == 2.0);
    TEST_ASSERT(conf->max_splits == 1000);
    
    delete conf;
    std::filesystem::remove("test_dpr.cfg");
}

void test_geometric_splitting_factors() {
    std::string config_content = R"(
splitting_method=DPR
splitting_factors_geometric=[2.0,5]
)";
    
    create_test_config_file("test_geometric.cfg", config_content);
    
    SplittingConf* conf = read_splitting_config("test_geometric.cfg", true);
    
    TEST_ASSERT(conf->splitting_method == SplittingMethod::DPR);
    TEST_ASSERT(conf->mu.size() == 5);
    TEST_ASSERT(conf->mu[0] == 1.0);
    TEST_ASSERT(conf->mu[1] == 2.0);
    TEST_ASSERT(conf->mu[2] == 4.0);
    TEST_ASSERT(conf->mu[3] == 8.0);
    TEST_ASSERT(conf->mu[4] == 16.0);
    
    delete conf;
    std::filesystem::remove("test_geometric.cfg");
}

void test_autotune_config() {
    std::string config_content = R"(
splitting_method=DPR
autotune=true
autotune_max_subsets=20
autotune_samples=5000
autotune_max_itrs=10
autotune_hmin_frac=0.05
)";
    
    create_test_config_file("test_autotune.cfg", config_content);
    
    SplittingConf* conf = read_splitting_config("test_autotune.cfg", true);
    
    TEST_ASSERT(conf->splitting_method == SplittingMethod::DPR);
    TEST_ASSERT(conf->autotune == true);
    TEST_ASSERT(conf->autotune_max_subsets == 20);
    TEST_ASSERT(conf->autotune_samples == 5000);
    TEST_ASSERT(conf->autotune_max_itrs == 10);
    TEST_ASSERT(conf->autotune_hmin_frac == 0.05);
    TEST_ASSERT(conf->nbr_of_subsets == 20);
    
    delete conf;
    std::filesystem::remove("test_autotune.cfg");
}

void test_if_value_agg_methods() {
    std::string config_content1 = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0]
if_value_agg_method=sum
)";
    
    create_test_config_file("test_if_sum.cfg", config_content1);
    SplittingConf* conf1 = read_splitting_config("test_if_sum.cfg", true);
    TEST_ASSERT(conf1->if_value_agg_method == IF_ValueAggregationMethod::sum);
    delete conf1;
    std::filesystem::remove("test_if_sum.cfg");
    
    std::string config_content2 = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0]
if_value_agg_method=mean
)";
    
    create_test_config_file("test_if_sum.cfg", config_content2);
    SplittingConf* conf2 = read_splitting_config("test_if_sum.cfg", true);
    TEST_ASSERT(conf2->if_value_agg_method == IF_ValueAggregationMethod::mean);
    delete conf2;
    std::filesystem::remove("test_if_sum.cfg");
    
    std::string config_content3 = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0]
if_value_agg_method=min_mean
)";
    
    create_test_config_file("test_if_min_mean.cfg", config_content3);
    SplittingConf* conf3 = read_splitting_config("test_if_min_mean.cfg", true);
    TEST_ASSERT(conf3->if_value_agg_method == IF_ValueAggregationMethod::min_mean);
    delete conf3;
    std::filesystem::remove("test_if_min_mean.cfg");
}

void test_color_parsing() {
    std::string config_content = R"(
splitting_method=RESTART
splits=[2]
levels=[10]
color_low=blue
color_high=yellow
)";
    
    create_test_config_file("test_colors.cfg", config_content);
    
    SplittingConf* conf = read_splitting_config("test_colors.cfg", true);
    
    TEST_ASSERT(conf->color_low == "\033[44;37m");
    TEST_ASSERT(conf->color_high == "\033[43;30m");
    
    delete conf;
    std::filesystem::remove("test_colors.cfg");
}

void test_comments_and_whitespace() {
    std::string config_content = R"(
# This is a comment
splitting_method = RESTART  # inline comment

# Another comment
splits = [2, 3]  # with spaces
levels=[10,20]   # without spaces

# Empty lines should be ignored

color_low=green
)";
    
    create_test_config_file("test_comments.cfg", config_content);
    
    SplittingConf* conf = read_splitting_config("test_comments.cfg", true);
    
    TEST_ASSERT(conf->splitting_method == SplittingMethod::RESTART);
    TEST_ASSERT(conf->splits.size() == 2);
    TEST_ASSERT(conf->levels.size() == 2);
    
    delete conf;
    std::filesystem::remove("test_comments.cfg");
}

void test_importance_function_ql_sum() {
    std::string config_content = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0]
importance_function=ql_sum
)";
    
    create_test_config_file("test_if_ql_sum.cfg", config_content);
    SplittingConf* conf = read_splitting_config("test_if_ql_sum.cfg", true);
    TEST_ASSERT(conf->importance_function == ImportanceFunction::ql_sum);
    delete conf;
    std::filesystem::remove("test_if_ql_sum.cfg");
}

void test_importance_function_ql_mean_weighted() {
    std::string config_content = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0]
importance_function=ql_mean_weighted
)";
    
    create_test_config_file("test_if_ql_mean_weighted.cfg", config_content);
    SplittingConf* conf = read_splitting_config("test_if_ql_mean_weighted.cfg", true);
    TEST_ASSERT(conf->importance_function == ImportanceFunction::ql_mean_weighted);
    delete conf;
    std::filesystem::remove("test_if_ql_mean_weighted.cfg");
}

void test_importance_function_pot_max() {
    std::string config_content = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0]
importance_function=pot_max
)";
    
    create_test_config_file("test_if_pot_max.cfg", config_content);
    SplittingConf* conf = read_splitting_config("test_if_pot_max.cfg", true);
    TEST_ASSERT(conf->importance_function == ImportanceFunction::pot_max);
    delete conf;
    std::filesystem::remove("test_if_pot_max.cfg");
}

void test_max_samples() {
    std::string config_content = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0]
max_samples=5000
)";
    
    create_test_config_file("test_max_samples.cfg", config_content);
    SplittingConf* conf = read_splitting_config("test_max_samples.cfg", true);
    TEST_ASSERT(conf->max_samples == 5000);
    delete conf;
    std::filesystem::remove("test_max_samples.cfg");
}

void test_autotune_method_geometric() {
    std::string config_content = R"(
splitting_method=DPR
autotune=true
autotune_method=geometric
)";
    
    create_test_config_file("test_autotune_geometric.cfg", config_content);
    SplittingConf* conf = read_splitting_config("test_autotune_geometric.cfg", true);
    TEST_ASSERT(conf->autotune_method == AutotuneMethod::geometric);
    delete conf;
    std::filesystem::remove("test_autotune_geometric.cfg");
}

void test_autotune_method_unconstrained() {
    std::string config_content = R"(
splitting_method=DPR
autotune=true
autotune_method=unconstrained
)";
    
    create_test_config_file("test_autotune_unconstrained.cfg", config_content);
    SplittingConf* conf = read_splitting_config("test_autotune_unconstrained.cfg", true);
    TEST_ASSERT(conf->autotune_method == AutotuneMethod::unconstrained);
    delete conf;
    std::filesystem::remove("test_autotune_unconstrained.cfg");
}

void test_autotune_include_data() {
    std::string config_content = R"(
splitting_method=DPR
autotune=true
autotune_include_data=true
)";
    
    create_test_config_file("test_autotune_include.cfg", config_content);
    SplittingConf* conf = read_splitting_config("test_autotune_include.cfg", true);
    TEST_ASSERT(conf->autotune_include_data == true);
    delete conf;
    std::filesystem::remove("test_autotune_include.cfg");
}

void test_autotune_break_early() {
    std::string config_content = R"(
splitting_method=DPR
autotune=true
autotune_break_early=false
)";
    
    create_test_config_file("test_autotune_break.cfg", config_content);
    SplittingConf* conf = read_splitting_config("test_autotune_break.cfg", true);
    TEST_ASSERT(conf->autotune_break_early == false);
    delete conf;
    std::filesystem::remove("test_autotune_break.cfg");
}

void test_autotune_spatial_smoothing_kernel() {
    std::string config_content = R"(
splitting_method=DPR
autotune=true
autotune_method=unconstrained
autotune_spatial_smoothing_kernel=[0.25,0.5,0.25]
)";
    
    create_test_config_file("test_spatial_smooth.cfg", config_content);
    SplittingConf* conf = read_splitting_config("test_spatial_smooth.cfg", true);
    TEST_ASSERT(conf->autotune_spatial_smoothing_kernel.size() == 3);
    TEST_ASSERT(conf->autotune_spatial_smoothing_kernel[0] == 0.25);
    TEST_ASSERT(conf->autotune_spatial_smoothing_kernel[1] == 0.5);
    TEST_ASSERT(conf->autotune_spatial_smoothing_kernel[2] == 0.25);
    delete conf;
    std::filesystem::remove("test_spatial_smooth.cfg");
}

void test_autotune_temporal_smoothing_alpha() {
    std::string config_content = R"(
splitting_method=DPR
autotune=true
autotune_method=unconstrained
autotune_temporal_smoothing_alpha=0.8
)";
    
    create_test_config_file("test_temporal_smooth.cfg", config_content);
    SplittingConf* conf = read_splitting_config("test_temporal_smooth.cfg", true);
    TEST_ASSERT(conf->autotune_temporal_smoothing_alpha == 0.8);
    delete conf;
    std::filesystem::remove("test_temporal_smooth.cfg");
}

int main() {
    std::cout << "Running splitting config tests..." << std::endl;
    int failed_tests = 0;
    
    RUN_TEST(test_restart_config_parsing, failed_tests);
    RUN_TEST(test_dpr_config_parsing, failed_tests);
    RUN_TEST(test_geometric_splitting_factors, failed_tests);
    RUN_TEST(test_autotune_config, failed_tests);
    RUN_TEST(test_if_value_agg_methods, failed_tests);
    RUN_TEST(test_color_parsing, failed_tests);
    RUN_TEST(test_comments_and_whitespace, failed_tests);
    RUN_TEST(test_importance_function_ql_sum, failed_tests);
    RUN_TEST(test_importance_function_ql_mean_weighted, failed_tests);
    RUN_TEST(test_importance_function_pot_max, failed_tests);
    RUN_TEST(test_max_samples, failed_tests);
    RUN_TEST(test_autotune_method_geometric, failed_tests);
    RUN_TEST(test_autotune_method_unconstrained, failed_tests);
    RUN_TEST(test_autotune_include_data, failed_tests);
    RUN_TEST(test_autotune_break_early, failed_tests);
    RUN_TEST(test_autotune_spatial_smoothing_kernel, failed_tests);
    RUN_TEST(test_autotune_temporal_smoothing_alpha, failed_tests);
    
    if (failed_tests == 0) {
        std::cout << "\n✓ All splitting config tests passed!" << std::endl;
        return 0;
    } else {
        std::cout << "\n✗ " << failed_tests << " test(s) failed" << std::endl;
        return 1;
    }
}
