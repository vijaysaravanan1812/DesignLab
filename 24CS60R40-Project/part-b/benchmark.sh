#!/bin/bash

# Ensure the result directory exists
RESULT_DIR="result"
mkdir -p $RESULT_DIR

# Define the test cases for concurrent requests and parallel connections
CONCURRENT_REQUESTS=(10000 100000 1000000)
PARALLEL_CONNECTIONS=(10 100 1000)

# Run benchmarks and store results
for req in "${CONCURRENT_REQUESTS[@]}"; do
    for conn in "${PARALLEL_CONNECTIONS[@]}"; do
        OUTPUT_FILE="$RESULT_DIR/result_${req}_${conn}.txt"
        echo "Running benchmark: ${req} requests, ${conn} parallel connections"
        redis-benchmark -n $req -c $conn -q > "$OUTPUT_FILE"
        echo "Results saved in $OUTPUT_FILE"
    done
done

echo "All benchmarks completed!"
