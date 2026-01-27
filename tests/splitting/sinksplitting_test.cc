/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <cassert>
#include <memory>
#include <stdexcept>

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

#include "sinksplitting.hh"
#include "splitting.hh"

// Test helper class to access private members
class SinkSplittingTest {
public:
    static size_t getCountsPerLvlSize(SinkSplitting& sink) {
        return sink.counts_per_lvl.size();
    }
    
    static unsigned int getCountsPerLvl(SinkSplitting& sink, sim_time rt, unsigned int lvl) {
        if (sink.counts_per_lvl.count(rt) == 0) return 0;
        return sink.counts_per_lvl[rt][lvl];
    }

    static size_t getIFValueSize(SinkSplitting& sink) {
        return sink.IF_values.size();
    }

    static unsigned int getIFValue(SinkSplitting& sink, unsigned int val) {
        if (sink.IF_values.count(val) == 0) return 0;
        return sink.IF_values[val];
    }
    
    // Helper methods for write_results testing
    static void addCountsPerLvl(SinkSplitting& sink, sim_time rt, unsigned int lvl, unsigned int count) {
        if (sink.counts_per_lvl.count(rt) == 0) {
            sink.counts_per_lvl[rt] = std::vector<unsigned int>(sink.nbr_of_subsets, 0);
        }
        sink.counts_per_lvl[rt][lvl] = count;
    }
    
    static void addIFValue(SinkSplitting& sink, unsigned int val, unsigned int count) {
        sink.IF_values[val] = count;
    }
    
    // Helper methods for _calculate_stats testing
    static void addRtPerLvl(SinkSplitting& sink, sim_time rt, unsigned int lvl, unsigned int count) {
        SplittingRunStatistics *stats = sink.get_stats();
        if (stats->rt_per_lvl.count(rt) == 0) {
            stats->rt_per_lvl[rt] = std::vector<unsigned int>(sink.nbr_of_subsets, 0);
        }
        stats->rt_per_lvl[rt][lvl] = count;
    }
    
    static void callCalculateStats(SinkSplitting& sink) {
        sink._calculate_stats();
    }
};

// Initialize the global config for testing
void init_test_config() {
    if (config == nullptr) {
        config = new Config();
        config->splitting_config = new SplittingConf();
        config->splitting_config->nbr_of_subsets = 3;
        config->splitting_config->splitting_method = SplittingMethod::RESTART;
        config->splitting_config->splits = {2, 3};
        config->splitting_config->levels = {10, 20};
        config->splitting_config->mu = {1.0, 2.0, 4.0};
        config->splitting_config->color_high = "";
        config->splitting_config->color_low = "";
    }
}

class MockPacket : public Packet {
public:
    static bool deleted;
    MockPacket(sim_time arrival_time) : Packet(arrival_time, 1, new PacketStats(), 0) {
        deleted = false;
    }
    ~MockPacket() {
        deleted = true;
    }
};

bool MockPacket::deleted = false;

void test_sinksplitting_constructor() {
    init_test_config();
    SinkSplitting sink(1, 10000);
    TEST_ASSERT(sink.my_id == 1);
    TEST_ASSERT(sink.get_stats() == nullptr);
}

void test_sinksplitting_stats_initialization() {
    SinkSplitting sink(2, 10000);
    sink.initialize_stats();
    SplittingRunStatistics *stats = sink.get_stats();
    TEST_ASSERT(stats != nullptr);
    TEST_ASSERT(stats->total_samples == 0);
    TEST_ASSERT(stats->total_events == 0);
    TEST_ASSERT(stats->nbr_of_splits == 0);
}

void test_sinksplitting_arrival() {
    SinkSplitting sink(3, 10000);
    sink.initialize_stats();
    sink.set_current_lvl(0);
    
    sim_time packet_creation_time = 10;
    sim_time arrival_time = 50;
    MockPacket *packet = new MockPacket(packet_creation_time);
    TEST_ASSERT(!MockPacket::deleted);
    
    sink.arrival(arrival_time, packet);
    
    TEST_ASSERT(MockPacket::deleted);
    SplittingRunStatistics *stats = sink.get_stats();
    TEST_ASSERT(stats->total_samples == 1);
    TEST_ASSERT(SinkSplittingTest::getCountsPerLvlSize(sink) == 1);
    TEST_ASSERT(SinkSplittingTest::getCountsPerLvl(sink, 40, 0) == 1);
}

void test_sinksplitting_if_values() {
    SinkSplitting sink(4, 10000);
    sink.initialize_stats();
    
    sink.add_if_value(5);
    sink.add_if_value(5);
    sink.add_if_value(10);
    
    TEST_ASSERT(SinkSplittingTest::getIFValueSize(sink) == 2);
    TEST_ASSERT(SinkSplittingTest::getIFValue(sink, 5) == 2);
    TEST_ASSERT(SinkSplittingTest::getIFValue(sink, 10) == 1);
}

void test_sinksplitting_reset() {
    SinkSplitting sink(5, 10000);
    sink.initialize_stats();
    sink.set_current_lvl(1);
    
    sim_time packet_creation_time = 20;
    sim_time arrival_time = 70;
    MockPacket *packet = new MockPacket(packet_creation_time);
    sink.arrival(arrival_time, packet);
    sink.add_if_value(15);
    
    sink.reset_count();

    TEST_ASSERT(SinkSplittingTest::getCountsPerLvlSize(sink) == 0);
    TEST_ASSERT(SinkSplittingTest::getIFValueSize(sink) == 0);
}

void test_sinksplitting_write_results_restart() {
    config->splitting_config->splitting_method = SplittingMethod::RESTART;
    SinkSplitting sink(6, 10000);
    sink.initialize_stats();
    
    sim_time rt1 = 100, rt2 = 200;
    SinkSplittingTest::addCountsPerLvl(sink, rt1, 0, 5);
    SinkSplittingTest::addCountsPerLvl(sink, rt2, 1, 3);
    SinkSplittingTest::addIFValue(sink, 10, 2);
    SinkSplittingTest::addIFValue(sink, 20, 4);
    
    sink.write_results();
    
    SplittingRunStatistics *stats = sink.get_stats();
    TEST_ASSERT(stats->nbr_of_splits == 1);
    TEST_ASSERT(stats->samples[sink.my_id] == 8);
    TEST_ASSERT(stats->rt_per_lvl[rt1][0] == 5);
    TEST_ASSERT(stats->rt_per_lvl[rt2][1] == 3);
    TEST_ASSERT(stats->total_IF_values[10] == 2);
    TEST_ASSERT(stats->total_IF_values[20] == 4);
    TEST_ASSERT(stats->total_events == 6);
}

void test_sinksplitting_write_results_dpr() {
    config->splitting_config->splitting_method = SplittingMethod::DPR;
    SinkSplitting sink(7, 10000);
    sink.initialize_stats();
    sink.reorder_new2old = {2, 0, 1};
    
    sim_time rt1 = 150;
    SinkSplittingTest::addCountsPerLvl(sink, rt1, 0, 7);
    SinkSplittingTest::addCountsPerLvl(sink, rt1, 1, 4);
    SinkSplittingTest::addIFValue(sink, 0, 3);
    
    sink.write_results();
    
    SplittingRunStatistics *stats = sink.get_stats();
    TEST_ASSERT(stats->nbr_of_splits == 1);
    TEST_ASSERT(stats->samples[sink.my_id] == 11);
    TEST_ASSERT(stats->rt_per_lvl[rt1][2] == 7);
    TEST_ASSERT(stats->rt_per_lvl[rt1][0] == 4);
    TEST_ASSERT(stats->total_IF_values[2] == 3);
    TEST_ASSERT(stats->total_events == 3);
}

void test_sinksplitting_clone() {
    SinkSplitting original(8, 10000);
    original.initialize_stats();
    original.mu_reorder = {1.0, 2.0, 3.0};
    original.reorder_old2new = {0, 1, 2};
    original.reorder_new2old = {0, 1, 2};
    
    EventList eventlist;
    ObjectCache cache(&eventlist);
    ClonableObject *cloned_obj = original.clone(&cache);
    SinkSplitting *cloned = dynamic_cast<SinkSplitting*>(cloned_obj);
    
    TEST_ASSERT(cloned != nullptr);
    TEST_ASSERT(cloned->my_id != original.my_id);
    TEST_ASSERT(cloned->mu_reorder == original.mu_reorder);
    TEST_ASSERT(cloned->reorder_old2new == original.reorder_old2new);
    TEST_ASSERT(cloned->reorder_new2old == original.reorder_new2old);
    
    cloned->mu_reorder[0] = 5.0;
    TEST_ASSERT(original.mu_reorder[0] != cloned->mu_reorder[0]);
    
    delete cloned;
}

void test_sinksplitting_calculate_stats_restart() {
    config->splitting_config->splitting_method = SplittingMethod::RESTART;
    config->splitting_config->splits = {2, 3};
    SinkSplitting sink(9, 10000);
    sink.initialize_stats();
    
    SinkSplittingTest::addRtPerLvl(sink, 100, 0, 6);
    SinkSplittingTest::addRtPerLvl(sink, 100, 1, 4);
    SinkSplittingTest::addRtPerLvl(sink, 200, 0, 3);
    SinkSplittingTest::addRtPerLvl(sink, 200, 2, 2);
    SinkSplittingTest::addRtPerLvl(sink, 300, 1, 5);
    SinkSplittingTest::addRtPerLvl(sink, 300, 2, 3);
    
    SinkSplittingTest::callCalculateStats(sink);
    
    SplittingRunStatistics *stats = sink.get_stats();
    TEST_ASSERT(stats->data_points.size() == 3);
    TEST_ASSERT(stats->data_points[0] == 100);
    TEST_ASSERT(stats->data_points[1] == 200);
    TEST_ASSERT(stats->data_points[2] == 300);
    
    TEST_ASSERT(stats->rt_total_per_lvl[0] == 9);
    TEST_ASSERT(stats->rt_total_per_lvl[1] == 9);
    TEST_ASSERT(stats->rt_total_per_lvl[2] == 5);
    
    TEST_ASSERT(stats->counts.size() == 3);
    TEST_ASSERT(stats->counts[0] == 10);
    TEST_ASSERT(stats->counts[1] == 5);
    TEST_ASSERT(stats->counts[2] == 8);
    
    TEST_ASSERT(stats->cdf_values.size() == 3);
    TEST_ASSERT(abs(stats->cdf_values[0] - 8.0/14.333333) < 1e-5);
    TEST_ASSERT(abs(stats->cdf_values[1] - 11.333333/14.333333) < 1e-5);
    TEST_ASSERT(stats->cdf_values[2] == 1.0);
    
    double pmf_sum = 0.0;
    for (double pmf : stats->pmf_values) pmf_sum += pmf;
    TEST_ASSERT(abs(pmf_sum - 1.0) < 1e-10);
}

void test_sinksplitting_calculate_stats_dpr() {
    config->splitting_config->splitting_method = SplittingMethod::DPR;
    config->splitting_config->mu = {1.0, 2.0, 4.0};
    SinkSplitting sink(10, 10000);
    sink.initialize_stats();
    
    SinkSplittingTest::addRtPerLvl(sink, 150, 0, 8);
    SinkSplittingTest::addRtPerLvl(sink, 150, 1, 4);
    SinkSplittingTest::addRtPerLvl(sink, 300, 1, 2);
    SinkSplittingTest::addRtPerLvl(sink, 300, 2, 1);
    SinkSplittingTest::addRtPerLvl(sink, 450, 0, 6);
    SinkSplittingTest::addRtPerLvl(sink, 450, 2, 2);
    
    SinkSplittingTest::callCalculateStats(sink);
    
    SplittingRunStatistics *stats = sink.get_stats();
    TEST_ASSERT(stats->data_points.size() == 3);
    TEST_ASSERT(stats->data_points[0] == 150);
    TEST_ASSERT(stats->data_points[1] == 300);
    TEST_ASSERT(stats->data_points[2] == 450);
    
    TEST_ASSERT(stats->rt_total_per_lvl[0] == 14);
    TEST_ASSERT(stats->rt_total_per_lvl[1] == 6);
    TEST_ASSERT(stats->rt_total_per_lvl[2] == 3);
    
    TEST_ASSERT(stats->counts.size() == 3);
    TEST_ASSERT(stats->counts[0] == 12);
    TEST_ASSERT(stats->counts[1] == 3);
    TEST_ASSERT(stats->counts[2] == 8);
    
    TEST_ASSERT(stats->cdf_values.size() == 3);
    TEST_ASSERT(abs(stats->cdf_values[0] - 10.0/17.75) < 1e-5);
    TEST_ASSERT(abs(stats->cdf_values[1] - 11.25/17.75) < 1e-5);
    TEST_ASSERT(stats->cdf_values[2] == 1.0);
    
    double pmf_sum = 0.0;
    for (double pmf : stats->pmf_values) pmf_sum += pmf;
    TEST_ASSERT(abs(pmf_sum - 1.0) < 1e-10);
}

void test_sinksplitting_level_setting() {
    SinkSplitting sink(11, 10000);
    sink.set_current_lvl(2);
}

void test_sinksplitting_calculate_stats_with_autotune() {
    config->splitting_config->splitting_method = SplittingMethod::DPR;
    config->splitting_config->mu = {1.0, 2.0, 4.0};
    config->splitting_config->autotune_include_data = true;
    
    SinkSplitting sink(12, 10000);
    sink.initialize_stats();
    
    SplittingRunStatistics *stats = sink.get_stats();
    stats->autotune_stats = new SplittingAutotuneStatistics();
    stats->autotune_stats->mu_itrs.push_back({1.0, 2.0, 4.0});
    stats->autotune_stats->occs.push_back({10, 5, 2});
    
    std::map<unsigned int, std::vector<unsigned int>> at_rt_per_lvl;
    at_rt_per_lvl[150] = {8, 4, 2};
    at_rt_per_lvl[300] = {6, 3, 1};
    at_rt_per_lvl[450] = {4, 2, 1};
    stats->autotune_stats->rt_per_lvl.push_back(at_rt_per_lvl);
    
    SinkSplittingTest::addRtPerLvl(sink, 150, 0, 8);
    SinkSplittingTest::addRtPerLvl(sink, 150, 1, 4);
    SinkSplittingTest::addRtPerLvl(sink, 300, 1, 2);
    SinkSplittingTest::addRtPerLvl(sink, 300, 2, 1);
    SinkSplittingTest::addRtPerLvl(sink, 450, 0, 6);
    SinkSplittingTest::addRtPerLvl(sink, 450, 2, 2);
    
    SinkSplittingTest::callCalculateStats(sink);
    
    TEST_ASSERT(stats->data_points.size() == 3);
    TEST_ASSERT(stats->data_points[0] == 150);
    TEST_ASSERT(stats->data_points[1] == 300);
    TEST_ASSERT(stats->data_points[2] == 450);
    
    double weight_150 = (8+8)/1.0 + (4+4)/2.0 + 2/4.0;
    double weight_300 = 6/1.0 + (2+3)/2.0 + (1+1)/4.0;
    double weight_450 = (6+4)/1.0 + 2/2.0 + (2+1)/4.0;
    double total_weight = weight_150 + weight_300 + weight_450;
    
    TEST_ASSERT(abs(stats->cdf_values[0] - weight_150/total_weight) < 1e-5);
    TEST_ASSERT(abs(stats->cdf_values[1] - (weight_150+weight_300)/total_weight) < 1e-5);
    TEST_ASSERT(stats->cdf_values[2] == 1.0);
    
    double pmf_sum = 0.0;
    for (double pmf : stats->pmf_values) pmf_sum += pmf;
    TEST_ASSERT(abs(pmf_sum - 1.0) < 1e-10);
    
    delete stats->autotune_stats;
    config->splitting_config->autotune_include_data = false;
}

int main() {
    std::cout << "Running SinkSplitting tests..." << std::endl;
    int failed_tests = 0;
    
    RUN_TEST(test_sinksplitting_constructor, failed_tests);
    RUN_TEST(test_sinksplitting_stats_initialization, failed_tests);
    RUN_TEST(test_sinksplitting_arrival, failed_tests);
    RUN_TEST(test_sinksplitting_if_values, failed_tests);
    RUN_TEST(test_sinksplitting_reset, failed_tests);
    RUN_TEST(test_sinksplitting_write_results_restart, failed_tests);
    RUN_TEST(test_sinksplitting_write_results_dpr, failed_tests);
    RUN_TEST(test_sinksplitting_calculate_stats_restart, failed_tests);
    RUN_TEST(test_sinksplitting_calculate_stats_dpr, failed_tests);
    RUN_TEST(test_sinksplitting_clone, failed_tests);
    RUN_TEST(test_sinksplitting_level_setting, failed_tests);
    RUN_TEST(test_sinksplitting_calculate_stats_with_autotune, failed_tests);

    
    if (failed_tests == 0) {
        std::cout << "\n✓ All SinkSplitting tests passed!" << std::endl;
        return 0;
    } else {
        std::cout << "\n✗ " << failed_tests << " test(s) failed" << std::endl;
        return 1;
    }
}
