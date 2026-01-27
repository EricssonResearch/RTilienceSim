/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <cassert>
#include <vector>
#include <fstream>
#include <cmath>
#include <filesystem>
#include <sstream>
#include <map>
#include <iomanip>
#include <cstdlib>
#include <sys/wait.h>
#include <unistd.h>
#include <algorithm>
#include <random>

#include "test_utils.hh"

// Test directories
const std::string DOT_FILES_DIR = "dot_files/";
const std::string GOLDEN_DIR = "golden_results/";
const std::string TEST_OUTPUT_DIR = "test_outputs/";
const std::string DAG_QUEUES_PATH = "../../src/dag_queues";

const int SIMULATION_TIME = 1e6;

// Helper function to compare floating point values with tolerance
bool compare_double(double a, double b, double tolerance = 1e-6) {
    return std::abs(a - b) < tolerance;
}

// Helper function to verify test directories exist
void verify_test_directories() {
    if (!std::filesystem::exists(DOT_FILES_DIR)) {
        throw std::runtime_error("DOT files directory not found: " + DOT_FILES_DIR);
    }
    if (!std::filesystem::exists(GOLDEN_DIR)) {
        throw std::runtime_error("Golden results directory not found: " + GOLDEN_DIR + ". Run generate_golden.sh first.");
    }
    // Create test output directory
    std::filesystem::create_directories(TEST_OUTPUT_DIR);
}

// Execute dag_queues with splitting and generate JSON output file
void run_dag_queues_with_splitting(const std::string& dot_file, const std::string& splitting_config, const std::string& json_output) {
    std::string config_file_path = json_output + ".cfg";
    std::ofstream config_file(config_file_path);
    if (!config_file.is_open()) {
        throw std::runtime_error("Failed to create config file: " + config_file_path);
    }
    config_file << splitting_config;
    config_file.close();
    
    if (!std::filesystem::exists(config_file_path)) {
        throw std::runtime_error("Config file was not created: " + config_file_path);
    }

    std::string command = DAG_QUEUES_PATH + " -X " + config_file_path + " -o " + json_output + " -l " + std::to_string(SIMULATION_TIME) + " -s 42 " + dot_file + " >/dev/null 2>&1";
    
    int exit_code = system(command.c_str());
    if (exit_code != 0) {
        throw std::runtime_error("dag_queues execution failed with exit code " + std::to_string(exit_code));
    }
}

void run_dag_queues_no_splitting(const std::string& dot_file, const std::string& json_output) {
    std::string command = DAG_QUEUES_PATH + " -o " + json_output + " -l " + std::to_string(SIMULATION_TIME) + " -s 42 " + dot_file + " >/dev/null 2>&1";
    
    int exit_code = system(command.c_str());
    if (exit_code != 0) {
        throw std::runtime_error("dag_queues execution failed with exit code " + std::to_string(exit_code));
    }
}

// Read JSON file content
std::string read_json_file(const std::string& json_file) {
    std::ifstream file(json_file);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open JSON file: " + json_file);
    }
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    return content;
}

// Parse number of subsets from rt_total_per_lvl array
int parse_subsets_from_json(const std::string& json_file) {
    std::string content = read_json_file(json_file);
    size_t rt_lvl_start = content.find("\"rt_total_per_lvl\": [");
    if (rt_lvl_start == std::string::npos) {
        throw std::runtime_error("rt_total_per_lvl not found in JSON");
    }
    rt_lvl_start += 21;
    size_t rt_lvl_end = content.find("]", rt_lvl_start);
    std::string rt_lvl_str = content.substr(rt_lvl_start, rt_lvl_end - rt_lvl_start);
    return std::count(rt_lvl_str.begin(), rt_lvl_str.end(), ',') + 1;
}

// Parse total_samples from JSON
unsigned int parse_total_samples_from_json(const std::string& json_file) {
    std::string content = read_json_file(json_file);
    size_t pos = content.find("\"total_samples\": ");
    if (pos == std::string::npos) {
        throw std::runtime_error("total_samples not found in JSON");
    }
    pos += 17;
    size_t end = content.find_first_of(",}", pos);
    return std::stoul(content.substr(pos, end - pos));
}

// Parse nbr_of_splits from JSON
unsigned int parse_nbr_of_splits_from_json(const std::string& json_file) {
    std::string content = read_json_file(json_file);
    size_t pos = content.find("\"nbr_of_splits\": ");
    if (pos == std::string::npos) {
        throw std::runtime_error("nbr_of_splits not found in JSON");
    }
    pos += 17;
    size_t end = content.find_first_of(",}", pos);
    return std::stoul(content.substr(pos, end - pos));
}

// Check for truncation errors in rt_total_per_lvl
bool check_rt_total_per_lvl_truncation(const std::string& json_file, unsigned int threshold = 100) {
    std::string content = read_json_file(json_file);
    
    size_t rt_lvl_start = content.find("\"rt_total_per_lvl\": [");
    if (rt_lvl_start == std::string::npos) {
        throw std::runtime_error("rt_total_per_lvl not found in JSON");
    }
    rt_lvl_start += 21;
    size_t rt_lvl_end = content.find("]", rt_lvl_start);
    std::string rt_lvl_str = content.substr(rt_lvl_start, rt_lvl_end - rt_lvl_start);
    
    std::vector<unsigned int> values;
    std::istringstream stream(rt_lvl_str);
    std::string token;
    while (std::getline(stream, token, ',')) {
        token.erase(0, token.find_first_not_of(" \t\n\r"));
        token.erase(token.find_last_not_of(" \t\n\r") + 1);
        if (!token.empty()) {
            values.push_back(std::stoul(token));
        }
    }
    
    // Check for 0 surrounded by values > threshold
    for (size_t i = 1; i < values.size() - 1; i++) {
        if (values[i] == 0 && values[i-1] > threshold && values[i+1] > threshold) {
            return false;  // Truncation error detected
        }
    }
    
    return true;  // No truncation errors
}

// Parse if_scale from splitting config
double parse_if_scale_from_config(const std::string& splitting_config) {
    std::istringstream stream(splitting_config);
    std::string line;
    while (std::getline(stream, line)) {
        if (line.find("if_scale=") != std::string::npos) {
            size_t pos = line.find("=");
            std::string value = line.substr(pos + 1);
            value.erase(0, value.find_first_not_of(" \t\n\r"));
            value.erase(value.find_last_not_of(" \t\n\r") + 1);
            return std::stod(value);
        }
    }
    return 1.0;  // Default value
}

// Parse JSON file and extract CDF as map of response_time -> cdf_value
std::map<double, double> parse_cdf_from_json(const std::string& json_file) {
    std::map<double, double> cdf_map;
    
    std::string content = read_json_file(json_file);
    
    std::vector<double> data_points;
    std::vector<double> cdf_values;
    
    // Extract data_points array
    size_t data_start = content.find("\"data_points\": [");
    if (data_start != std::string::npos) {
        data_start += 17; // length of "data_points": [
        size_t data_end = content.find("],", data_start);
        if (data_end == std::string::npos) {
            data_end = content.find("]}", data_start);
        }
        std::string data_str = content.substr(data_start, data_end - data_start);
        std::istringstream data_stream(data_str);
        std::string token;
        while (std::getline(data_stream, token, ',')) {
            // Trim whitespace
            token.erase(0, token.find_first_not_of(" \t\n\r"));
            token.erase(token.find_last_not_of(" \t\n\r") + 1);
            if (!token.empty()) {
                try {
                    data_points.push_back(std::stod(token));
                } catch (const std::exception& e) {
                    std::cerr << "Error parsing data_points token: '" << token << "' - " << e.what() << std::endl;
                    throw;
                }
            }
        }
    }
    
    // Extract cdf_values array (correctly weighted for splitting)
    size_t cdf_start = content.find("\"cdf_values\": [");
    if (cdf_start != std::string::npos) {
        cdf_start += 15; // length of "cdf_values": [
        size_t cdf_end = content.find("],", cdf_start);
        if (cdf_end == std::string::npos) {
            cdf_end = content.find("]}", cdf_start);
        }
        std::string cdf_str = content.substr(cdf_start, cdf_end - cdf_start);
        std::istringstream cdf_stream(cdf_str);
        std::string token;
        while (std::getline(cdf_stream, token, ',')) {
            // Trim whitespace
            token.erase(0, token.find_first_not_of(" \t\n\r"));
            token.erase(token.find_last_not_of(" \t\n\r") + 1);
            if (!token.empty()) {
                try {
                    cdf_values.push_back(std::stod(token));
                } catch (const std::exception& e) {
                    std::cerr << "Error parsing cdf_values token: '" << token << "' - " << e.what() << std::endl;
                    throw;
                }
            }
        }
    } else {
        // Fallback: calculate CDF from counts (for non-splitting data)
        std::cout << "Warning: No cdf_values found in " << json_file << ", calculating from counts" << std::endl;
        std::vector<double> counts;
        size_t counts_start = content.find("\"counts\": [");
        if (counts_start != std::string::npos) {
            counts_start += 12; // length of "counts": [
            size_t counts_end = content.find("],", counts_start);
            if (counts_end == std::string::npos) {
                counts_end = content.find("]}", counts_start);
            }
            std::string counts_str = content.substr(counts_start, counts_end - counts_start);
            
            std::istringstream counts_stream(counts_str);
            std::string token;
            while (std::getline(counts_stream, token, ',')) {
                // Trim whitespace
                token.erase(0, token.find_first_not_of(" \t\n\r"));
                token.erase(token.find_last_not_of(" \t\n\r") + 1);
                if (!token.empty()) {
                    try {
                        counts.push_back(std::stod(token));
                    } catch (const std::exception& e) {
                        std::cerr << "Error parsing counts token: '" << token << "' - " << e.what() << std::endl;
                        throw;
                    }
                }
            }
            
            // Calculate CDF from counts
            double total = 0;
            for (double count : counts) total += count;
            
            if (total > 0) {
                double cumulative = 0;
                for (size_t i = 0; i < counts.size(); i++) {
                    cumulative += counts[i];
                    cdf_values.push_back(cumulative / total);
                }
            }
        }
    }
    
    // Build CDF map: response_time -> cdf_value
    if (data_points.size() == cdf_values.size()) {
        // Perfect match - use all values
        for (size_t i = 0; i < data_points.size(); i++) {
            cdf_map[data_points[i]] = cdf_values[i];
        }
    } else if (cdf_values.size() == data_points.size() + 1) {
        // CDF has one extra value (final 1.0) - use first N values
        for (size_t i = 0; i < data_points.size(); i++) {
            cdf_map[data_points[i]] = cdf_values[i];
        }
    }
    
    return cdf_map;
}

// Interpolate CDF value at given response time
double interpolate_cdf(const std::map<double, double>& cdf_map, double rt) {
    auto it = cdf_map.lower_bound(rt);
    
    if (it == cdf_map.end()) {
        // rt is beyond all data points, return 1.0
        return 1.0;
    }
    
    if (it == cdf_map.begin() || it->first == rt) {
        // rt is at or before first data point, return exact value
        return it->second;
    }
    
    // Linear interpolation between two points
    auto prev_it = std::prev(it);
    double x1 = prev_it->first, y1 = prev_it->second;
    double x2 = it->first, y2 = it->second;
    
    return y1 + (y2 - y1) * (rt - x1) / (x2 - x1);
}

// Compare JSON files by comparing CDF values at common response times
bool compare_json_files(const std::string& system_name, const std::string& current_json, double ks_threshold = 0.05, const std::string& reference_json = "") {
    std::string golden_json = reference_json.empty() ? GOLDEN_DIR + system_name + ".json" : reference_json;
    
    if (!std::filesystem::exists(golden_json)) {
        throw std::runtime_error("Reference JSON file not found: " + golden_json);
    }
    
    auto current_cdf = parse_cdf_from_json(current_json);
    auto golden_cdf = parse_cdf_from_json(golden_json);
    
    if (current_cdf.empty() || golden_cdf.empty()) {
        std::cout << "Empty CDF data" << std::endl;
        return false;
    }
    
    // Kolmogorov-Smirnov test: max absolute difference between CDFs
    double max_diff = 0.0;
    double max_diff_rt = 0.0;
    
    for (const auto& [rt, golden_cdf_val] : golden_cdf) {
        double current_cdf_val = interpolate_cdf(current_cdf, rt);
        double diff = std::abs(current_cdf_val - golden_cdf_val);
        
        if (diff > max_diff) {
            max_diff = diff;
            max_diff_rt = rt;
        }
    }
    
    if (max_diff > ks_threshold) {
        std::ostringstream error_msg;
        error_msg << "Max difference at rt=" << max_diff_rt << ": golden=" 
                  << interpolate_cdf(golden_cdf, max_diff_rt) << ", current=" 
                  << interpolate_cdf(current_cdf, max_diff_rt);
        throw std::runtime_error(error_msg.str());
    }
    
    return true;
}

void run_splitting_test(const std::string& test_name, const std::string& system_name, 
                      const std::string& splitting_config, int expected_subsets, double tolerance = 0.05, const std::string& reference_json = "",
                      int expected_samples = -1, int expected_splits = -1, bool compare_cdf = true) {
    std::string json_output = TEST_OUTPUT_DIR + test_name;
    std::string dot_file_path = DOT_FILES_DIR + system_name + ".dot";
    
    run_dag_queues_with_splitting(dot_file_path, splitting_config, json_output);

    int num_subsets = parse_subsets_from_json(json_output + ".json");
    if (num_subsets != expected_subsets) {
        throw std::runtime_error("Expected " + std::to_string(expected_subsets) + 
                               " subsets, got " + std::to_string(num_subsets));
    }
    
    if (expected_samples >= 0) {
        unsigned int total_samples = parse_total_samples_from_json(json_output + ".json");
        if (total_samples != (unsigned int)expected_samples) {
            throw std::runtime_error("Expected " + std::to_string(expected_samples) + 
                                   " samples, got " + std::to_string(total_samples));
        }
    }
    
    if (expected_splits >= 0) {
        unsigned int nbr_of_splits = parse_nbr_of_splits_from_json(json_output + ".json");
        if (nbr_of_splits != (unsigned int)expected_splits) {
            throw std::runtime_error("Expected " + std::to_string(expected_splits) + 
                                   " splits, got " + std::to_string(nbr_of_splits));
        }
    }
    
    // Only check for truncation if if_scale == 1.0
    if (parse_if_scale_from_config(splitting_config) == 1.0) {
        if (!check_rt_total_per_lvl_truncation(json_output + ".json")) {
            throw std::runtime_error("Truncation error detected in rt_total_per_lvl: 0 surrounded by large values");
        }
    }
    
    if (compare_cdf) {
        compare_json_files(system_name, json_output + ".json", tolerance, reference_json);
    }
}


void test_mm1_restart_simple() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=RESTART
splits=[2]
levels=[10]
max_samples=100000
)";
    int expected_subsets = 2;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_mm1_restart_complex() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=RESTART
splits=[5, 5, 5, 5, 5, 5]
levels=[5, 10, 15, 20, 25, 30]
max_samples=100000
)";
    int expected_subsets = 7;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_mm1_restart_nosplit() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=RESTART
splits=[1, 1, 1, 1, 1, 1]
levels=[5, 10, 15, 20, 25, 30]
max_samples=100000
)";
    int expected_subsets = 7;

    std::string dot_file_path = DOT_FILES_DIR + system_name + ".dot";
    std::string output_file = TEST_OUTPUT_DIR + std::string(__func__) + "_ref";
    
    run_dag_queues_no_splitting(dot_file_path, output_file);

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets, 1e-9, output_file + ".json");
}


void test_mm1_dpr_simple() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
max_samples=100000
)";
    int expected_subsets = 4;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_mm1_dpr_complex() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.4,3.8,5.2,6.6,8.0,9.4,10.8,12.2,13.6,15.0,16.4,17.8,19.2,20.6,22.0,23.4,24.8,26.2,27.6,29.0,30.4,31.8,33.2,34.6,36.0,37.4,38.8,40.2,41.6]
max_samples=100000
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_mm1_dpr_complex_reordering() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[15.0,3.8,29.0,1.0,40.2,12.2,24.8,6.6,37.4,19.2,2.4,33.2,10.8,26.2,41.6,5.2,17.8,36.0,9.4,22.0,38.8,13.6,27.6,8.0,20.6,34.6,16.4,30.4,23.4,31.8]
max_samples=100000
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_mm1_dpr_geometric() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors_geometric=[1.2, 50]
max_samples=100000
)";
    int expected_subsets = 50;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_mm1_dpr_autotune_geometric() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
autotune = true
autotune_method = geometric
autotune_max_subsets = 30
autotune_samples = 10000
autotune_max_itrs = 5
max_samples=100000
autotune_hmin_frac = 0.01
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_mm1_dpr_autotune_unconstrained_with_s_and_t() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
autotune = true
autotune_method = unconstrained
autotune_temporal_smoothing_alpha = 0.25
autotune_max_subsets = 30
autotune_samples = 10000
autotune_max_itrs = 5
max_samples=100000
autotune_hmin_frac = 0.01
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_mm1_dpr_autotune_unconstrained_no_s_with_t() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
autotune = true
autotune_method = unconstrained
autotune_spatial_smoothing_kernel = [1.0]
autotune_temporal_smoothing_alpha = 0.25
autotune_max_subsets = 30
autotune_samples = 10000
autotune_max_itrs = 5
max_samples=100000
autotune_hmin_frac = 0.01
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_mm1_dpr_autotune_unconstrained_with_s_no_t() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
autotune = true
autotune_method = unconstrained
autotune_max_subsets = 30
autotune_samples = 10000
autotune_max_itrs = 5
max_samples=100000
autotune_hmin_frac = 0.01
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_mm1_dpr_autotune_unconstrained_no_s_no_t() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
autotune = true
autotune_method = unconstrained
autotune_spatial_smoothing_kernel = [1.0]
autotune_max_subsets = 30
autotune_samples = 10000
autotune_max_itrs = 5
max_samples=100000
autotune_hmin_frac = 0.01
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_mm1_dpr_nosplit() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0]
max_samples=1000000
)";
    int expected_subsets = 20;

    std::string dot_file_path = DOT_FILES_DIR + system_name + ".dot";
    std::string output_file = TEST_OUTPUT_DIR + std::string(__func__) + "_ref";
    
    run_dag_queues_no_splitting(dot_file_path, output_file);

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets, 1e-9, output_file + ".json");
}

void test_mm1_restart_max_samples() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=RESTART
splits=[2]
levels=[10]
max_samples=1000
)";
    int expected_subsets = 2;
    int expected_samples = 1000;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets, 0.05, "", expected_samples, -1, false);
}

void test_mm1_restart_max_splits() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=RESTART
splits=[2]
levels=[10]
max_splits=100
)";
    int expected_subsets = 2;
    int expected_splits = 100 + 1;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets, 0.05, "", -1, expected_splits, false);
}

void test_mm1_dpr_max_samples() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
max_samples=1000
)";
    int expected_subsets = 4;
    int expected_samples = 1000;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets, 0.05, "", expected_samples, -1, false);
}

void test_mm1_dpr_max_splits() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
max_splits=100
)";
    int expected_subsets = 4;
    int expected_splits = 100 + 1;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets, 0.05, "", -1, expected_splits, false);
}

void test_mm1_dpr_importance_pot_max() {
    std::string system_name = "single_exp_queue";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
importance_function=pot_max
max_samples=100000
)";
    int expected_subsets = 4;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_restart_simple() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=RESTART
splits=[2]
levels=[10]
max_samples=100000
)";
    int expected_subsets = 2;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_restart_complex() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=RESTART
splits=[5, 5, 5, 5, 5, 5]
levels=[15, 30, 45, 60, 75, 90]
max_samples=100000
)";
    int expected_subsets = 7;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_restart_nosplit() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=RESTART
splits=[1, 1, 1, 1, 1, 1]
levels=[15, 30, 45, 60, 75, 90]
)";
    int expected_subsets = 7;

    std::string dot_file_path = DOT_FILES_DIR + system_name + ".dot";
    std::string output_file = TEST_OUTPUT_DIR + std::string(__func__) + "_ref";

    run_dag_queues_no_splitting(dot_file_path, output_file);

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets, 1e-9, output_file + ".json");
}

void test_multiqueue_dpr_simple() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
max_samples=100000
)";
    int expected_subsets = 4;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_complex() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,1.2,1.9,2.6,3.3,4.0,4.7,5.4,6.1,6.8,7.5,8.2,8.9,9.6,10.3,11.0,11.7,12.4,13.1,13.8,14.5,15.2,15.9,16.6,17.3,18.0,18.7,19.4,20.1,20.8]
max_samples=100000
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_complex_reordering() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[7.5,1.9,14.5,1.0,20.1,6.1,12.4,3.3,18.7,9.6,1.2,16.6,5.4,13.1,20.8,2.6,8.9,18.0,4.7,11.0,19.4,6.8,13.8,4.0,10.3,17.3,8.2,15.2,11.7,15.9]
max_samples=100000
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_geometric() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors_geometric=[1.2, 30]
max_samples=100000
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_autotune_geometric() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
autotune = true
autotune_method = geometric
autotune_max_subsets = 30
autotune_samples = 10000
autotune_max_itrs = 5
max_samples=100000
autotune_hmin_frac = 0.01
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_autotune_unconstrained_with_s_and_t() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
autotune = true
autotune_method = unconstrained
autotune_temporal_smoothing_alpha = 0.25
autotune_max_subsets = 30
autotune_samples = 10000
autotune_max_itrs = 5
max_samples=100000
autotune_hmin_frac = 0.01
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_autotune_unconstrained_no_s_with_t() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
autotune = true
autotune_method = unconstrained
autotune_spatial_smoothing_kernel = [1.0]
autotune_temporal_smoothing_alpha = 0.25
autotune_max_subsets = 30
autotune_samples = 10000
autotune_max_itrs = 5
max_samples=100000
autotune_hmin_frac = 0.01
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_autotune_unconstrained_with_s_no_t() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
autotune = true
autotune_method = unconstrained
autotune_max_subsets = 30
autotune_samples = 10000
autotune_max_itrs = 5
max_samples=100000
autotune_hmin_frac = 0.01
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_autotune_unconstrained_no_s_no_t() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
autotune = true
autotune_method = unconstrained
autotune_spatial_smoothing_kernel = [1.0]
autotune_max_subsets = 30
autotune_samples = 10000
autotune_max_itrs = 5
max_samples=100000
autotune_hmin_frac = 0.01
)";
    int expected_subsets = 30;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_importance_pot_max() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
importance_function=pot_max
max_samples=100000
)";
    int expected_subsets = 4;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_importance_ql_mean_weighted() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
importance_function=ql_mean_weighted
max_samples=100000
)";
    int expected_subsets = 4;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_if_value_agg_mean() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
if_value_agg_method=mean
max_samples=100000
)";
    int expected_subsets = 4;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_if_value_agg_min_mean() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
if_value_agg_method=min_mean
max_samples=100000
)";
    int expected_subsets = 4;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_minmean_and_qlmw() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
importance_function=ql_mean_weighted
if_value_agg_method=min_mean
max_samples=100000
)";
    int expected_subsets = 4;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_mean_and_potmax() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
importance_function=potmax
if_value_agg_method=mean
max_samples=100000
)";
    int expected_subsets = 4;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_if_scale_high() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
if_scale=2.0
max_samples=100000
)";
    int expected_subsets = 4;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_if_scale_low() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0,2.0,3.0,4.0]
if_scale=0.5
max_samples=100000
)";
    int expected_subsets = 4;

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}

void test_multiqueue_dpr_nosplit() {
    std::string system_name = "multi_exp_queues";
    std::string splitting_config = R"(
splitting_method=DPR
splitting_factors=[1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0]
)";
    int expected_subsets = 20;

    std::string dot_file_path = DOT_FILES_DIR + system_name + ".dot";
    std::string output_file = TEST_OUTPUT_DIR + std::string(__func__) + "_ref";
    
    run_dag_queues_no_splitting(dot_file_path, output_file);

    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets, 1e-9, output_file + ".json");
}

int main() {
    std::cout << "Running splitting regression tests..." << std::endl;
    int failed_tests = 0;
    
    verify_test_directories();
    
    RUN_TEST(test_mm1_restart_simple, failed_tests);
    RUN_TEST(test_mm1_restart_complex, failed_tests);
    RUN_TEST(test_mm1_restart_nosplit, failed_tests);
    RUN_TEST(test_mm1_dpr_simple, failed_tests);
    RUN_TEST(test_mm1_dpr_complex, failed_tests);
    RUN_TEST(test_mm1_dpr_complex_reordering, failed_tests);
    RUN_TEST(test_mm1_dpr_geometric, failed_tests);
    RUN_TEST(test_mm1_dpr_autotune_geometric, failed_tests);
    RUN_TEST(test_mm1_dpr_autotune_unconstrained_with_s_and_t, failed_tests);
    RUN_TEST(test_mm1_dpr_autotune_unconstrained_no_s_with_t, failed_tests);
    RUN_TEST(test_mm1_dpr_autotune_unconstrained_with_s_no_t, failed_tests);
    RUN_TEST(test_mm1_dpr_autotune_unconstrained_no_s_no_t, failed_tests);
    RUN_TEST(test_mm1_dpr_nosplit, failed_tests);
    RUN_TEST(test_mm1_restart_max_samples, failed_tests);
    RUN_TEST(test_mm1_restart_max_splits, failed_tests);
    RUN_TEST(test_mm1_dpr_max_samples, failed_tests);
    RUN_TEST(test_mm1_dpr_max_splits, failed_tests);
    RUN_TEST(test_mm1_dpr_importance_pot_max, failed_tests);
    RUN_TEST(test_multiqueue_restart_simple, failed_tests);
    RUN_TEST(test_multiqueue_restart_complex, failed_tests);
    RUN_TEST(test_multiqueue_restart_nosplit, failed_tests);
    RUN_TEST(test_multiqueue_dpr_simple, failed_tests);
    RUN_TEST(test_multiqueue_dpr_complex, failed_tests);
    RUN_TEST(test_multiqueue_dpr_complex_reordering, failed_tests);
    RUN_TEST(test_multiqueue_dpr_geometric, failed_tests);
    RUN_TEST(test_multiqueue_dpr_autotune_geometric, failed_tests);
    RUN_TEST(test_multiqueue_dpr_autotune_unconstrained_with_s_and_t, failed_tests);
    RUN_TEST(test_multiqueue_dpr_autotune_unconstrained_no_s_with_t, failed_tests);
    RUN_TEST(test_multiqueue_dpr_autotune_unconstrained_with_s_no_t, failed_tests);
    RUN_TEST(test_multiqueue_dpr_autotune_unconstrained_no_s_no_t, failed_tests);
    RUN_TEST(test_multiqueue_dpr_importance_pot_max, failed_tests);
    RUN_TEST(test_multiqueue_dpr_importance_ql_mean_weighted, failed_tests);
    RUN_TEST(test_multiqueue_dpr_if_value_agg_mean, failed_tests);
    RUN_TEST(test_multiqueue_dpr_if_value_agg_min_mean, failed_tests);
    RUN_TEST(test_multiqueue_dpr_minmean_and_qlmw, failed_tests);
    RUN_TEST(test_multiqueue_dpr_mean_and_potmax, failed_tests);
    RUN_TEST(test_multiqueue_dpr_if_scale_high, failed_tests);
    RUN_TEST(test_multiqueue_dpr_if_scale_low, failed_tests);
    RUN_TEST(test_multiqueue_dpr_nosplit, failed_tests);

    
    if (failed_tests == 0) {
        std::cout << "\n✓ All regression tests passed!" << std::endl;
        return 0;
    } else {
        std::cout << "\n✗ " << failed_tests << " test(s) failed" << std::endl;
        return 1;
    }
}
