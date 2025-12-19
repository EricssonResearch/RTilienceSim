#!/bin/bash


# Parse command line arguments
RUN_REGRESSION=false
if [ "$1" = "--with-regression" ]; then
    RUN_REGRESSION=true
fi

# Build all tests
echo "Building all tests..."
make all

# Check if build succeeded
if [ $? -ne 0 ]; then
    echo "Build failed!"
    exit 1
fi

echo "Running all tests..."
echo

# Run core tests
LINESEP=$(printf -- '-%.0s' {1..50})$'\n'

./sinksplitting_test
echo "$LINESEP"
./splitting_config_test
echo "$LINESEP"
./statesplitting_test
echo "$LINESEP"
./method_dpr_test

# Run regression tests only if flag is provided
if [ "$RUN_REGRESSION" = true ]; then
    echo "$LINESEP"
    ./splitting_regression_test
else
    echo
    echo "Skipping regression tests (use --with-regression flag to include)"
fi

echo
echo "All tests completed!"