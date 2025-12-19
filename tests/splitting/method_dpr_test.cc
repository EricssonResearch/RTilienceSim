/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <cassert>
#include <vector>
#include <algorithm>
#include <numeric>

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
#include "statesplitting.hh"
#include "method_dpr.hh"

// Initialize the global config for testing
void init_test_config() {
    if (config == nullptr) {
        config = new Config();
        config->splitting_config = new SplittingConf();
        config->splitting_config->nbr_of_subsets = 4;
        config->splitting_config->splitting_method = SplittingMethod::DPR;
        config->splitting_config->splits = {2, 3, 4};
        config->splitting_config->levels = {10, 20, 30};
        config->splitting_config->mu = {8.0, 2.0, 6.0, 4.0}; // Unsorted for testing, smallest = 2.0
        config->splitting_config->color_high = "";
        config->splitting_config->color_low = "";
    }
}

void test_dpr_reordering() {
    init_test_config();
    
    EventList eventlist;
    std::vector<Queue*> queues;
    SinkSplitting sink(1, 10000);
    std::vector<Split*> splits;
    std::vector<StateSync*> statesyncs;
    std::vector<Source*> sources;
    std::vector<Join*> joins;
    
    StateSplitting state = {
        .current_lvl = 0,
        .termination_lvl = 3,
        .q = queues,
        .elp = &eventlist,
        .sink = &sink,
        .splits = splits,
        .statesyncs = statesyncs,
        .sources = sources,
        .joins = joins
    };
    
    DPR_reordering(&state);
    
    // Verify reorder_new2old mapping
    // Original mu: [8.0, 2.0, 6.0, 4.0]
    // Sorted mu:   [2.0, 4.0, 6.0, 8.0]
    // new2old should map: [1, 3, 2, 0] (indices of sorted order)
    TEST_ASSERT(sink.reorder_new2old.size() == 4);
    TEST_ASSERT(sink.reorder_new2old[0] == 1); // Smallest mu (2.0) was at index 1
    TEST_ASSERT(sink.reorder_new2old[1] == 3); // Second smallest mu (4.0) was at index 3
    TEST_ASSERT(sink.reorder_new2old[2] == 2); // Third smallest mu (6.0) was at index 2
    TEST_ASSERT(sink.reorder_new2old[3] == 0); // Largest mu (8.0) was at index 0
    
    // Verify reorder_old2new mapping (inverse)
    TEST_ASSERT(sink.reorder_old2new.size() == 4);
    TEST_ASSERT(sink.reorder_old2new[0] == 3); // Original index 0 -> new index 3
    TEST_ASSERT(sink.reorder_old2new[1] == 0); // Original index 1 -> new index 0
    TEST_ASSERT(sink.reorder_old2new[2] == 2); // Original index 2 -> new index 2
    TEST_ASSERT(sink.reorder_old2new[3] == 1); // Original index 3 -> new index 1
    
    // Verify mu_reorder is sorted and normalized
    TEST_ASSERT(sink.mu_reorder.size() == 4);
    TEST_ASSERT(sink.mu_reorder[0] == 1.0); // 2.0/2.0 = 1.0 (normalized by smallest)
    TEST_ASSERT(sink.mu_reorder[1] == 2.0); // 4.0/2.0 = 2.0
    TEST_ASSERT(sink.mu_reorder[2] == 3.0); // 6.0/2.0 = 3.0
    TEST_ASSERT(sink.mu_reorder[3] == 4.0); // 8.0/2.0 = 4.0
    
    // Verify current_lvl was updated based on reordering
    // Original current_lvl = 0, reorder_old2new[0] = 3
    TEST_ASSERT(state.current_lvl == 3);
}

void test_dpr_reordering_already_sorted() {
    // Update config with already sorted mu
    config->splitting_config->mu = {2.0, 4.0, 6.0, 8.0};
    
    EventList eventlist;
    std::vector<Queue*> queues;
    SinkSplitting sink(2, 10000);
    std::vector<Split*> splits;
    std::vector<StateSync*> statesyncs;
    std::vector<Source*> sources;
    std::vector<Join*> joins;
    
    StateSplitting state = {
        .current_lvl = 2,
        .termination_lvl = 3,
        .q = queues,
        .elp = &eventlist,
        .sink = &sink,
        .splits = splits,
        .statesyncs = statesyncs,
        .sources = sources,
        .joins = joins
    };
    
    DPR_reordering(&state);
    
    // When already sorted, reorder_new2old should be identity mapping
    TEST_ASSERT(sink.reorder_new2old[0] == 0);
    TEST_ASSERT(sink.reorder_new2old[1] == 1);
    TEST_ASSERT(sink.reorder_new2old[2] == 2);
    TEST_ASSERT(sink.reorder_new2old[3] == 3);
    
    // reorder_old2new should also be identity mapping
    TEST_ASSERT(sink.reorder_old2new[0] == 0);
    TEST_ASSERT(sink.reorder_old2new[1] == 1);
    TEST_ASSERT(sink.reorder_old2new[2] == 2);
    TEST_ASSERT(sink.reorder_old2new[3] == 3);
    
    // current_lvl should remain unchanged
    TEST_ASSERT(state.current_lvl == 2);
}

int main() {
    std::cout << "Running method_dpr tests..." << std::endl;
    int failed_tests = 0;
    
    RUN_TEST(test_dpr_reordering, failed_tests);
    RUN_TEST(test_dpr_reordering_already_sorted, failed_tests);
    
    if (failed_tests == 0) {
        std::cout << "\n✓ All method_dpr tests passed!" << std::endl;
        return 0;
    } else {
        std::cout << "\n✗ " << failed_tests << " test(s) failed" << std::endl;
        return 1;
    }
}