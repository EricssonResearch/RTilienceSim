# Splitting Tests

Tests for RESTART and DPR splitting methods.

## Quick Start

```bash
# Run unit tests only
./run.sh

# Run with regression tests (requires setup below)
./run.sh --with-regression
```

## Regression Test Setup (One-Time)

Only needed for regression tests:

```bash
# 1. Build dag_queues executable
cd ../../src && make release && cd -

# 2. Generate golden standards (baseline without splitting)
./generate_golden.sh
```

Re-run `generate_golden.sh` only when updating baseline results.

## Test Structure

### Unit Tests
- `sinksplitting_test.cc` - SinkSplitting class functionality
- `splitting_config_test.cc` - Configuration file parsing
- `statesplitting_test.cc` - StateSplitting struct operations
- `method_dpr_test.cc` - DPR reordering and normalization

### Regression Tests
- `splitting_regression_test.cc` - End-to-end validation against golden standards
- Compares splitting results to non-splitting baseline using Kolmogorov-Smirnov test
- Config files and outputs saved to `test_outputs/` for debugging

## Directory Structure

```
dot_files/          # System models (.dot files)
golden_results/     # Baseline results (no splitting)
test_outputs/       # Test outputs (.json, .cfg files)
```

## Scripts

### `run.sh`
Builds tests in `tests/splitting/` and runs them. Use `--with-regression` to include regression tests.

### `generate_golden.sh`
Generates baseline results without splitting. Only needed before first regression test run or when updating baselines.

### `compare_results.ipynb`
Jupyter notebook for comparing and visualizing regression test results. Useful for debugging failed tests.

## Adding Regression Tests

Add test functions to `splitting_regression_test.cc`:

```cpp
void test_new_case() {
    std::string system_name = "single_exp_queue";
    int expected_subsets = 5;
    std::string splitting_config = R"(
splitting_method=RESTART
splits=[2, 3]
levels=[10, 20]
)";
    run_splitting_test(std::string(__func__), system_name, splitting_config, expected_subsets);
}
```

Call it in `main()`. Results saved to `test_outputs/` for inspection with `compare_results.ipynb`.