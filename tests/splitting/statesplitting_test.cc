/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <cassert>
#include <vector>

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

// Mock Event class for testing
class MockEvent : public Event {
public:
    MockEvent(sim_time time) : Event(time) {}
    virtual int doit(void) override { return 1; }
    virtual ClonableObject *clone(ObjectCache *) override {
        return new MockEvent(getTime());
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

void test_statesplitting_initialization() {
    init_test_config();
    
    EventList eventlist;
    std::vector<Queue*> queues;
    SinkSplitting sink(1, 10000);
    std::vector<Split*> splits;
    std::vector<StateSync*> statesyncs;
    std::vector<Source*> sources;
    std::vector<Join*> joins;
    std::vector<std::vector<unsigned int>> paths;

    StateSplitting state = {
        .current_lvl = 0,
        .termination_lvl = 2,
        .q = queues,
        .elp = &eventlist,
        .sink = &sink,
        .splits = splits,
        .statesyncs = statesyncs,
        .sources = sources,
        .joins = joins,
        .paths = paths
    };
    
    TEST_ASSERT(state.current_lvl == 0);
    TEST_ASSERT(state.termination_lvl == 2);
    TEST_ASSERT(state.elp == &eventlist);
    TEST_ASSERT(state.sink == &sink);
    TEST_ASSERT(state.q.empty());
    TEST_ASSERT(state.splits.empty());
    TEST_ASSERT(state.statesyncs.empty());
    TEST_ASSERT(state.sources.empty());
    TEST_ASSERT(state.joins.empty());
    TEST_ASSERT(state.paths.empty());
}

void test_statesplitting_clone_function() {
    init_test_config();
    
    EventList *eventlist = new EventList();
    ObjectCache *cache = new ObjectCache(eventlist);
    eventlist->cache = cache;
    
    MockEvent *mock_event = new MockEvent(100);
    eventlist->insert(mock_event);
    
    std::vector<Queue*> queues;
    queues.push_back(reinterpret_cast<Queue*>(0x1000));
    queues.push_back(reinterpret_cast<Queue*>(0x1001));
    
    SinkSplitting *sink = new SinkSplitting(1, 10000);
    
    std::vector<Split*> splits;
    splits.push_back(reinterpret_cast<Split*>(0x2000));
    
    std::vector<StateSync*> statesyncs;
    statesyncs.push_back(reinterpret_cast<StateSync*>(0x3000));
    statesyncs.push_back(reinterpret_cast<StateSync*>(0x3001));
    
    std::vector<Source*> sources;
    sources.push_back(reinterpret_cast<Source*>(0x4000));
    
    std::vector<Join*> joins;
    joins.push_back(reinterpret_cast<Join*>(0x5000));
   
    std::vector<std::vector<unsigned int>> paths;
    paths.push_back(std::vector<unsigned int>(3, 2));
    paths.push_back(std::vector<unsigned int>(4, 5));

    StateSplitting original = {
        .current_lvl = 1,
        .termination_lvl = 2,
        .q = queues,
        .elp = eventlist,
        .sink = sink,
        .splits = splits,
        .statesyncs = statesyncs,
        .sources = sources,
        .joins = joins,
        .paths = paths
    };
    
    StateSplitting* cloned = state_clone(&original);
    
    TEST_ASSERT(cloned->current_lvl == original.current_lvl);
    TEST_ASSERT(cloned->termination_lvl == 0);
    TEST_ASSERT(cloned->q.size() == original.q.size());
    TEST_ASSERT(cloned->splits.size() == original.splits.size());
    TEST_ASSERT(cloned->statesyncs.size() == original.statesyncs.size());
    TEST_ASSERT(cloned->sources.size() == original.sources.size());
    TEST_ASSERT(cloned->joins.size() == original.joins.size());
    TEST_ASSERT(cloned->paths.size() == original.paths.size());
    TEST_ASSERT(cloned->q.size() == 2);
    TEST_ASSERT(cloned->splits.size() == 1);
    TEST_ASSERT(cloned->statesyncs.size() == 2);
    TEST_ASSERT(cloned->sources.size() == 1);
    TEST_ASSERT(cloned->joins.size() == 1);
    TEST_ASSERT(cloned->paths.size() == 2);
    TEST_ASSERT(cloned != &original);
    TEST_ASSERT(cloned->elp != original.elp);
    TEST_ASSERT(cloned->q.data() != original.q.data());
    TEST_ASSERT(cloned->splits.data() != original.splits.data());
    TEST_ASSERT(cloned->statesyncs.data() != original.statesyncs.data());
    TEST_ASSERT(cloned->sources.data() != original.sources.data());
    TEST_ASSERT(cloned->joins.data() != original.joins.data());

}

int main() {
    std::cout << "Running StateSplitting tests..." << std::endl;
    int failed_tests = 0;
    
    RUN_TEST(test_statesplitting_initialization, failed_tests);
    RUN_TEST(test_statesplitting_clone_function, failed_tests);
    
    if (failed_tests == 0) {
        std::cout << "\n✓ All StateSplitting tests passed!" << std::endl;
        return 0;
    } else {
        std::cout << "\n✗ " << failed_tests << " test(s) failed" << std::endl;
        return 1;
    }
}
