#!/bin/bash

# Script to generate golden standards from DOT files
# Golden standards are generated WITHOUT splitting (no -X flag)
# to compare against splitting methods for efficiency
# Usage: ./generate_golden.sh

set -e

DOT_FILES_DIR="dot_files"
GOLDEN_DIR="golden_results"
DAG_QUEUES="../../src/dag_queues"
SIMULATION_TIME=1000000000

# Create directories
mkdir -p "$GOLDEN_DIR"

echo "Generating golden standards from DOT files (without splitting)..."
echo "Warning: this may take significant time"

# Process each DOT file in the dot_files directory
for dot_file in "$DOT_FILES_DIR"/*.dot; do
    if [ ! -f "$dot_file" ]; then
        echo "No DOT files found in $DOT_FILES_DIR/"
        exit 1
    fi
    
    basename=$(basename "$dot_file" .dot)
    golden_file="$GOLDEN_DIR/${basename}"
    
    echo "Processing $basename..."
    
    # Generate golden CDF WITHOUT splitting for comparison
    if "$DAG_QUEUES" -o "$golden_file" -l $SIMULATION_TIME -s 42 "$dot_file" >/dev/null 2>&1; then
        echo "✓ Generated golden standard for $basename"
    else
        echo "✗ Failed to generate golden standard for $basename"
        exit 1
    fi
done

echo "Golden standard generation completed!"