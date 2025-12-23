#!/bin/bash

# Script to update reference files for regression tests
# Based on the manual process described in the instructions

# Get all test names from run.sh
AVAILABLE_TESTS=$(grep -o '[a-z_]*_test()' run.sh | sed 's/_test()//' | grep -v '^test$')

# Function to update references for a specific test
update_test_refs() {
    local test_name=$1
    echo "Updating references for: $test_name"
    
    # Temporarily modify FAIL to not exit
    sed -i.bak 's/^FAIL=.*/FAIL='\''echo Failed'\''/' run.sh
    
    # Run the specific test
    TESTS=$test_name sh run.sh
    
    # Determine reference directory based on test type
    local ref_dir="Ref"
    case $test_name in
        state_fail) ref_dir="SFailRef" ;;
        slotted) ref_dir="SlottedRef" ;;
        clone) ref_dir="CloneRef" ;;
        restart) ref_dir="RefRestart" ;;
        scheduling) ref_dir="SchedRef" ;;
    esac
    
    # Copy files if they exist
    if [ -d "Res" ]; then
        [ -n "$(ls Res/*.err 2>/dev/null)" ] && cp Res/*.err $ref_dir/
        [ -n "$(ls Res/*.log 2>/dev/null)" ] && cp Res/*.log $ref_dir/
        [ -n "$(ls Res/*.json 2>/dev/null)" ] && cp Res/*.json $ref_dir/
        [ -n "$(ls Res/*.txt 2>/dev/null)" ] && cp Res/*.txt $ref_dir/
        echo "Updated $ref_dir with new reference files"
    fi
    
    if [ -d "ResRestart" ]; then
        [ -n "$(ls ResRestart/*.err 2>/dev/null)" ] && cp ResRestart/*.err $ref_dir/
        [ -n "$(ls ResRestart/*.log 2>/dev/null)" ] && cp ResRestart/*.log $ref_dir/
        echo "Updated $ref_dir with new restart reference files"
    fi
    
    # Restore original FAIL setting
    mv run.sh.bak run.sh
}

# Main script logic
if [ $# -eq 0 ]; then
    echo "No tests specified, running all available tests..."
    set -- $AVAILABLE_TESTS
fi

for test in "$@"; do
    if echo "$AVAILABLE_TESTS" | grep -q "\b$test\b"; then
        update_test_refs "$test"
    else
        echo "Unknown test: $test"
        echo "Available tests: $AVAILABLE_TESTS"
    fi
done

echo "Reference update complete!"