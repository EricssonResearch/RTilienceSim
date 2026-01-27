/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <cassert>
#include <vector>
#include <algorithm>
#include <numeric>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <cstdlib>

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

// Test directories
const std::string DOT_FILES_DIR = "dot_files/";
const std::string TEST_OUTPUT_DIR = "test_outputs/";
const std::string DAG_QUEUES_PATH = "../../src/dag_queues";
const int SIMULATION_TIME = 1e6;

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

// Helper function to run dag_queues with splitting config
void run_dag_queues_with_splitting(const std::string& dot_file, const std::string& splitting_config, const std::string& json_output) {
    std::string config_file_path = json_output + ".cfg";
    std::ofstream config_file(config_file_path);
    if (!config_file.is_open()) {
        throw std::runtime_error("Failed to create config file: " + config_file_path);
    }
    config_file << splitting_config;
    config_file.close();
    
    std::string command = DAG_QUEUES_PATH + " -X " + config_file_path + " -o " + json_output + " -l " + std::to_string(SIMULATION_TIME) + " -s 42 " + dot_file + " >/dev/null 2>&1";
    
    int exit_code = system(command.c_str());
    if (exit_code != 0) {
        throw std::runtime_error("dag_queues execution failed with exit code " + std::to_string(exit_code));
    }
}

// Helper function to parse autotune_stats from JSON
bool parse_autotune_stats_exists(const std::string& json_file) {
    std::ifstream file(json_file);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open JSON file: " + json_file);
    }
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    return content.find("\"autotune_stats\"") != std::string::npos && 
           content.find("\"autotune_stats\": null") == std::string::npos;
}

// Helper function to parse max_subsets from autotune_stats
int parse_autotune_max_subsets(const std::string& json_file) {
    std::ifstream file(json_file);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open JSON file: " + json_file);
    }
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    size_t mu_itrs_start = content.find("\"mu_itrs\": [");
    if (mu_itrs_start == std::string::npos) {
        throw std::runtime_error("mu_itrs not found in autotune_stats");
    }
    
    mu_itrs_start += 12;
    size_t first_array_start = content.find("[", mu_itrs_start);
    if (first_array_start == std::string::npos) {
        throw std::runtime_error("No arrays found in mu_itrs");
    }
    
    size_t first_array_end = content.find("]", first_array_start);
    std::string first_array = content.substr(first_array_start + 1, first_array_end - first_array_start - 1);
    
    return std::count(first_array.begin(), first_array.end(), ',') + 1;
}

// Helper function to parse max_itrs from autotune_stats
int parse_autotune_max_itrs(const std::string& json_file) {
    std::ifstream file(json_file);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open JSON file: " + json_file);
    }
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    size_t mu_itrs_start = content.find("\"mu_itrs\": [");
    if (mu_itrs_start == std::string::npos) {
        throw std::runtime_error("mu_itrs not found in autotune_stats");
    }
    
    mu_itrs_start += 12;  // Move past "mu_itrs": [
    size_t mu_itrs_end = content.find("]", mu_itrs_start);
    
    // Find the matching closing bracket for the outer array
    int bracket_depth = 1;
    size_t pos = mu_itrs_start;
    while (bracket_depth > 0 && pos < content.length()) {
        if (content[pos] == '[') bracket_depth++;
        else if (content[pos] == ']') bracket_depth--;
        if (bracket_depth > 0) pos++;
    }
    mu_itrs_end = pos;
    
    std::string mu_itrs_section = content.substr(mu_itrs_start, mu_itrs_end - mu_itrs_start);
    
    // Count inner arrays by counting opening brackets
    return std::count(mu_itrs_section.begin(), mu_itrs_section.end(), '[');
}

// Helper function to check if first mu_itrs is all 1.0
bool check_first_mu_all_ones(const std::string& json_file) {
    std::ifstream file(json_file);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open JSON file: " + json_file);
    }
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    size_t mu_itrs_start = content.find("\"mu_itrs\": [");
    if (mu_itrs_start == std::string::npos) return false;
    
    size_t first_array_start = content.find("[", mu_itrs_start + 12);
    if (first_array_start == std::string::npos) return false;
    
    size_t first_array_end = content.find("]", first_array_start);
    std::string first_array = content.substr(first_array_start + 1, first_array_end - first_array_start - 1);
    
    std::istringstream stream(first_array);
    std::string token;
    while (std::getline(stream, token, ',')) {
        token.erase(0, token.find_first_not_of(" \t\n\r"));
        token.erase(token.find_last_not_of(" \t\n\r") + 1);
        if (!token.empty() && std::stod(token) != 1.0) return false;
    }
    return true;
}

// Helper function to check if last mu_itrs is not all 1.0
bool check_last_mu_not_all_ones(const std::string& json_file) {
    std::ifstream file(json_file);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open JSON file: " + json_file);
    }
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    size_t mu_itrs_start = content.find("\"mu_itrs\": [");
    if (mu_itrs_start == std::string::npos) return false;
    
    // Find the last inner array by searching backwards
    size_t mu_itrs_end = mu_itrs_start + 12;
    int bracket_depth = 1;
    while (bracket_depth > 0 && mu_itrs_end < content.length()) {
        if (content[mu_itrs_end] == '[') bracket_depth++;
        else if (content[mu_itrs_end] == ']') bracket_depth--;
        if (bracket_depth > 0) mu_itrs_end++;
    }
    
    size_t last_array_end = content.rfind("]", mu_itrs_end - 1);
    size_t last_array_start = content.rfind("[", last_array_end);
    std::string last_array = content.substr(last_array_start + 1, last_array_end - last_array_start - 1);
    
    std::istringstream stream(last_array);
    std::string token;
    while (std::getline(stream, token, ',')) {
        token.erase(0, token.find_first_not_of(" \t\n\r"));
        token.erase(token.find_last_not_of(" \t\n\r") + 1);
        if (!token.empty() && std::stod(token) != 1.0) return true;
    }
    return false;
}

// Helper function to check all probs vectors sum to 1.0
bool check_probs_sum_to_one(const std::string& json_file, double tolerance = 1e-6) {
    std::ifstream file(json_file);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open JSON file: " + json_file);
    }
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    size_t probs_start = content.find("\"probs\": [");
    if (probs_start == std::string::npos) return false;
    
    probs_start += 10;  // Move past "probs": [
    
    // Find the matching closing bracket
    int bracket_depth = 1;
    size_t pos = probs_start;
    while (bracket_depth > 0 && pos < content.length()) {
        if (content[pos] == '[') bracket_depth++;
        else if (content[pos] == ']') bracket_depth--;
        if (bracket_depth > 0) pos++;
    }
    
    std::string probs_section = content.substr(probs_start, pos - probs_start);
    
    // Parse each inner array and check sum
    size_t array_start = 0;
    while ((array_start = probs_section.find("[", array_start)) != std::string::npos) {
        size_t array_end = probs_section.find("]", array_start);
        std::string array_str = probs_section.substr(array_start + 1, array_end - array_start - 1);
        
        double sum = 0.0;
        std::istringstream stream(array_str);
        std::string token;
        while (std::getline(stream, token, ',')) {
            token.erase(0, token.find_first_not_of(" \t\n\r"));
            token.erase(token.find_last_not_of(" \t\n\r") + 1);
            if (!token.empty()) {
                sum += std::stod(token);
            }
        }
        
        if (std::abs(sum - 1.0) > tolerance) return false;
        
        array_start = array_end + 1;
    }
    
    return true;
}

// Generic helper to parse last array from autotune_stats field
template<typename T>
std::vector<T> parse_last_autotune_array(const std::string& json_file, const std::string& field_name) {
    std::ifstream file(json_file);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open JSON file: " + json_file);
    }
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    std::string search_str = "\"" + field_name + "\": [";
    size_t field_start = content.find(search_str);
    if (field_start == std::string::npos) {
        throw std::runtime_error(field_name + " not found in JSON");
    }
    
    // Find the end of the field array
    size_t pos = field_start + search_str.length();
    int bracket_depth = 1;
    while (bracket_depth > 0 && pos < content.length()) {
        if (content[pos] == '[') bracket_depth++;
        else if (content[pos] == ']') bracket_depth--;
        pos++;
    }
    size_t field_end = pos - 1;
    
    // Find the last inner array by searching backwards from the end
    size_t last_array_end = content.rfind("]", field_end - 1);
    size_t last_array_start = content.rfind("[", last_array_end);
    std::string last_array = content.substr(last_array_start + 1, last_array_end - last_array_start - 1);
    
    std::vector<T> values;
    std::istringstream stream(last_array);
    std::string token;
    while (std::getline(stream, token, ',')) {
        token.erase(0, token.find_first_not_of(" \t\n\r"));
        token.erase(token.find_last_not_of(" \t\n\r") + 1);
        if (!token.empty()) {
            if constexpr (std::is_same_v<T, double>) {
                values.push_back(std::stod(token));
            } else if constexpr (std::is_same_v<T, unsigned int>) {
                values.push_back(std::stoul(token));
            }
        }
    }
    
    return values;
}

// Generic test runner for autotune tests
void run_autotune_test(const std::string& test_name, int max_subsets, int max_itrs, const std::string& dot_file = "single_exp_queue") {
    std::filesystem::create_directories(TEST_OUTPUT_DIR);
    
    std::string splitting_config = 
        "splitting_method=DPR\n"
        "autotune = true\n"
        "autotune_break_early = false\n"
        "autotune_max_subsets = " + std::to_string(max_subsets) + "\n"
        "autotune_samples = 10000\n"
        "autotune_max_itrs = " + std::to_string(max_itrs) + "\n"
        "autotune_hmin_frac = 0.01\n";
    
    std::string json_output = TEST_OUTPUT_DIR + test_name;
    std::string dot_file_path = DOT_FILES_DIR + dot_file + ".dot";
    
    run_dag_queues_with_splitting(dot_file_path, splitting_config, json_output);
    
    TEST_ASSERT(parse_autotune_stats_exists(json_output + ".json"));
    
    int actual_subsets = parse_autotune_max_subsets(json_output + ".json");
    if (actual_subsets != max_subsets) {
        throw std::runtime_error("Expected " + std::to_string(max_subsets) + 
                               " subsets, got " + std::to_string(actual_subsets));
    }
    
    int actual_itrs = parse_autotune_max_itrs(json_output + ".json");
    if (actual_itrs != max_itrs + 1) {
        throw std::runtime_error("Expected " + std::to_string(max_itrs + 1) + 
                               " iterations (max_itrs + 1), got " + std::to_string(actual_itrs));
    }
    
    if (!check_first_mu_all_ones(json_output + ".json")) {
        throw std::runtime_error("First mu_itrs should be all 1.0");
    }
    
    if (!check_last_mu_not_all_ones(json_output + ".json")) {
        throw std::runtime_error("Last mu_itrs should not be all 1.0");
    }
    
    if (!check_probs_sum_to_one(json_output + ".json")) {
        throw std::runtime_error("All probs vectors should sum to 1.0");
    }
}

void test_autotune_max_subsets_10() {
    run_autotune_test(std::string(__func__), 10, 5);
}

void test_autotune_max_subsets_30() {
    run_autotune_test(std::string(__func__), 30, 5);
}

void test_autotune_max_itrs_3() {
    run_autotune_test(std::string(__func__), 20, 3);
}

void test_autotune_max_itrs_10() {
    run_autotune_test(std::string(__func__), 20, 10);
}

void test_autotune_method_geometric() {
    std::filesystem::create_directories(TEST_OUTPUT_DIR);
    
    std::string splitting_config = 
        "splitting_method=DPR\n"
        "autotune=true\n"
        "autotune_method=geometric\n"
        "autotune_break_early=false\n"
        "autotune_max_subsets=15\n"
        "autotune_samples=10000\n"
        "autotune_max_itrs=3\n";
    
    std::string json_output = TEST_OUTPUT_DIR + std::string(__func__);
    std::string dot_file_path = DOT_FILES_DIR + std::string("single_exp_queue.dot");
    
    run_dag_queues_with_splitting(dot_file_path, splitting_config, json_output);
    TEST_ASSERT(parse_autotune_stats_exists(json_output + ".json"));
    
    std::vector<double> mu_values = parse_last_autotune_array<double>(json_output + ".json", "mu_itrs");
    
    TEST_ASSERT(mu_values.size() >= 2);
    for (size_t i = 2; i < mu_values.size(); i++) {
        double ratio1 = mu_values[i-1] / mu_values[i-2];
        double ratio2 = mu_values[i] / mu_values[i-1];
        TEST_ASSERT(std::abs(ratio1 - ratio2) < 0.1);
    }
}

void test_autotune_method_unconstrained() {
    std::filesystem::create_directories(TEST_OUTPUT_DIR);
    
    std::string splitting_config = 
        "splitting_method=DPR\n"
        "autotune=true\n"
        "autotune_method=unconstrained\n"
        "autotune_break_early=false\n"
        "autotune_max_subsets=15\n"
        "autotune_samples=10000\n"
        "autotune_max_itrs=3\n";
    
    std::string json_output = TEST_OUTPUT_DIR + std::string(__func__);
    std::string dot_file_path = DOT_FILES_DIR + std::string("single_exp_queue.dot");
    
    run_dag_queues_with_splitting(dot_file_path, splitting_config, json_output);
    TEST_ASSERT(parse_autotune_stats_exists(json_output + ".json"));
    
    std::vector<double> mu_values = parse_last_autotune_array<double>(json_output + ".json", "mu_itrs");
    
    TEST_ASSERT(mu_values.size() >= 3);
    bool is_geometric = true;
    for (size_t i = 2; i < mu_values.size(); i++) {
        double ratio1 = mu_values[i-1] / mu_values[i-2];
        double ratio2 = mu_values[i] / mu_values[i-1];
        if (std::abs(ratio1 - ratio2) / ratio1 > 0.05) {
            is_geometric = false;
            break;
        }
    }
    TEST_ASSERT(!is_geometric);
    
    std::vector<unsigned int> occs_values = parse_last_autotune_array<unsigned int>(json_output + ".json", "occs");
    
    TEST_ASSERT(occs_values.size() >= 3);
    unsigned int min_occ = *std::min_element(occs_values.begin(), occs_values.end());
    unsigned int max_occ = *std::max_element(occs_values.begin(), occs_values.end());
    TEST_ASSERT(max_occ <= 5 * min_occ);
}

void test_autotune_break_early_true() {
    std::filesystem::create_directories(TEST_OUTPUT_DIR);
    
    std::string splitting_config = 
        "splitting_method=DPR\n"
        "autotune=true\n"
        "autotune_break_early=true\n"
        "autotune_max_subsets=8\n"
        "autotune_samples=10000\n"
        "autotune_max_itrs=100\n";
    
    std::string json_output = TEST_OUTPUT_DIR + std::string(__func__);
    std::string dot_file_path = DOT_FILES_DIR + std::string("single_exp_queue.dot");
    
    run_dag_queues_with_splitting(dot_file_path, splitting_config, json_output);
    TEST_ASSERT(parse_autotune_stats_exists(json_output + ".json"));
    
    int actual_itrs = parse_autotune_max_itrs(json_output + ".json");
    TEST_ASSERT(actual_itrs < 101);
}

void test_autotune_hmin_frac() {
    std::filesystem::create_directories(TEST_OUTPUT_DIR);
    
    // Low hmin_frac - should converge faster
    std::string splitting_config_low = 
        "splitting_method=DPR\n"
        "autotune=true\n"
        "autotune_method=unconstrained\n"
        "autotune_break_early=false\n"
        "autotune_hmin_frac=0.01\n"
        "autotune_max_subsets=50\n"
        "autotune_samples=10000\n"
        "autotune_max_itrs=5\n";
    
    std::string json_output_low = TEST_OUTPUT_DIR + std::string(__func__) + "_low";
    std::string dot_file_path = DOT_FILES_DIR + std::string("single_exp_queue.dot");
    
    run_dag_queues_with_splitting(dot_file_path, splitting_config_low, json_output_low);
    
    // High hmin_frac - should converge slower
    std::string splitting_config_high = 
        "splitting_method=DPR\n"
        "autotune=true\n"
        "autotune_method=unconstrained\n"
        "autotune_break_early=false\n"
        "autotune_hmin_frac=0.2\n"
        "autotune_max_subsets=50\n"
        "autotune_samples=10000\n"
        "autotune_max_itrs=5\n";
    
    std::string json_output_high = TEST_OUTPUT_DIR + std::string(__func__) + "_high";
    
    run_dag_queues_with_splitting(dot_file_path, splitting_config_high, json_output_high);
    
    // Check that low hmin_frac has more non-zero occs (reached more subsets)
    std::vector<unsigned int> occs_low = parse_last_autotune_array<unsigned int>(json_output_low + ".json", "occs");
    std::vector<unsigned int> occs_high = parse_last_autotune_array<unsigned int>(json_output_high + ".json", "occs");
    
    int non_zero_low = 0;
    for (unsigned int occ : occs_low) {
        if (occ > 0) non_zero_low++;
    }
    
    int non_zero_high = 0;
    for (unsigned int occ : occs_high) {
        if (occ > 0) non_zero_high++;
    }
    
    TEST_ASSERT(non_zero_low > non_zero_high);
}

void test_autotune_spatial_smoothing() {
    std::filesystem::create_directories(TEST_OUTPUT_DIR);
    
    // With spatial smoothing (default kernel)
    std::string splitting_config_smooth = 
        "splitting_method=DPR\n"
        "autotune=true\n"
        "autotune_method=unconstrained\n"
        "autotune_break_early=false\n"
        "autotune_max_subsets=15\n"
        "autotune_samples=10000\n"
        "autotune_max_itrs=2\n";
    
    std::string json_output_smooth = TEST_OUTPUT_DIR + std::string(__func__) + "_smooth";
    std::string dot_file_path = DOT_FILES_DIR + std::string("single_exp_queue.dot");
    
    run_dag_queues_with_splitting(dot_file_path, splitting_config_smooth, json_output_smooth);
    
    // Without spatial smoothing
    std::string splitting_config_no_smooth = 
        "splitting_method=DPR\n"
        "autotune=true\n"
        "autotune_method=unconstrained\n"
        "autotune_break_early=false\n"
        "autotune_spatial_smoothing_kernel=[1.0]\n"
        "autotune_max_subsets=15\n"
        "autotune_samples=10000\n"
        "autotune_max_itrs=2\n";
    
    std::string json_output_no_smooth = TEST_OUTPUT_DIR + std::string(__func__) + "_no_smooth";
    
    run_dag_queues_with_splitting(dot_file_path, splitting_config_no_smooth, json_output_no_smooth);
    
    std::vector<double> mu_smooth = parse_last_autotune_array<double>(json_output_smooth + ".json", "mu_itrs");
    std::vector<double> mu_no_smooth = parse_last_autotune_array<double>(json_output_no_smooth + ".json", "mu_itrs");
    
    // Calculate smoothness: sum of absolute differences between consecutive mu values
    double smoothness_smooth = 0.0;
    for (size_t i = 1; i < mu_smooth.size(); i++) {
        smoothness_smooth += std::abs(mu_smooth[i] - mu_smooth[i-1]);
    }
    
    double smoothness_no_smooth = 0.0;
    for (size_t i = 1; i < mu_no_smooth.size(); i++) {
        smoothness_no_smooth += std::abs(mu_no_smooth[i] - mu_no_smooth[i-1]);
    }
    
    TEST_ASSERT(smoothness_smooth < smoothness_no_smooth);
}

void test_autotune_temporal_smoothing() {
    std::filesystem::create_directories(TEST_OUTPUT_DIR);
    
    // No temporal smoothing (alpha=1.0) - mu should change more between iterations
    std::string splitting_config_no_smooth = 
        "splitting_method=DPR\n"
        "autotune=true\n"
        "autotune_method=unconstrained\n"
        "autotune_break_early=false\n"
        "autotune_temporal_smoothing_alpha=1.0\n"
        "autotune_max_subsets=20\n"
        "autotune_samples=10000\n"
        "autotune_max_itrs=3\n";
    
    std::string json_output_no_smooth = TEST_OUTPUT_DIR + std::string(__func__) + "_no_smooth";
    std::string dot_file_path = DOT_FILES_DIR + std::string("single_exp_queue.dot");
    
    run_dag_queues_with_splitting(dot_file_path, splitting_config_no_smooth, json_output_no_smooth);
    
    // Heavy temporal smoothing (alpha=0.01) - mu should change less between iterations
    std::string splitting_config_smooth = 
        "splitting_method=DPR\n"
        "autotune=true\n"
        "autotune_method=unconstrained\n"
        "autotune_break_early=false\n"
        "autotune_temporal_smoothing_alpha=0.01\n"
        "autotune_max_subsets=20\n"
        "autotune_samples=10000\n"
        "autotune_max_itrs=3\n";
    
    std::string json_output_smooth = TEST_OUTPUT_DIR + std::string(__func__) + "_smooth";
    
    run_dag_queues_with_splitting(dot_file_path, splitting_config_smooth, json_output_smooth);
    
    // Get final mu values and calculate total change from initial [1,1,1,...]
    std::vector<double> mu_no_smooth = parse_last_autotune_array<double>(json_output_no_smooth + ".json", "mu_itrs");
    std::vector<double> mu_smooth = parse_last_autotune_array<double>(json_output_smooth + ".json", "mu_itrs");
    
    double change_no_smooth = 0.0;
    for (size_t i = 0; i < mu_no_smooth.size(); i++) {
        change_no_smooth += std::abs(mu_no_smooth[i] - 1.0);
    }
    
    double change_smooth = 0.0;
    for (size_t i = 0; i < mu_smooth.size(); i++) {
        change_smooth += std::abs(mu_smooth[i] - 1.0);
    }
    
    TEST_ASSERT(change_no_smooth > change_smooth);
}

int main() {
    std::cout << "Running method_dpr tests..." << std::endl;
    int failed_tests = 0;
    
    RUN_TEST(test_dpr_reordering, failed_tests);
    RUN_TEST(test_dpr_reordering_already_sorted, failed_tests);
    RUN_TEST(test_autotune_max_subsets_10, failed_tests);
    RUN_TEST(test_autotune_max_subsets_30, failed_tests);
    RUN_TEST(test_autotune_max_itrs_3, failed_tests);
    RUN_TEST(test_autotune_max_itrs_10, failed_tests);
    RUN_TEST(test_autotune_method_geometric, failed_tests);
    RUN_TEST(test_autotune_method_unconstrained, failed_tests);
    RUN_TEST(test_autotune_break_early_true, failed_tests);
    RUN_TEST(test_autotune_hmin_frac, failed_tests);
    RUN_TEST(test_autotune_spatial_smoothing, failed_tests);
    RUN_TEST(test_autotune_temporal_smoothing, failed_tests);
    
    if (failed_tests == 0) {
        std::cout << "\n✓ All method_dpr tests passed!" << std::endl;
        return 0;
    } else {
        std::cout << "\n✗ " << failed_tests << " test(s) failed" << std::endl;
        return 1;
    }
}
