#!/usr/bin/env bash

set -euo pipefail

cd "$(dirname "$0")/.."

COUNT=1000000
WARMUPS=3
REPETITIONS=10

CHUNK_SIZES=(4096 16384 65536)

# 1. Build:
cmake --build build

# 2. Benchmark 2D Torus:
for CHUNK in "${CHUNK_SIZES[@]}"; do

    mpirun -np 9 --map-by core --bind-to core \
        ./build/benchmark_broadcast \
        torus_2d "$COUNT" "$CHUNK" \
        "$WARMUPS" "$REPETITIONS" local_core

done

# 3. Benchmark 3D Torus:
for CHUNK in "${CHUNK_SIZES[@]}"; do

    mpirun -np 27 --oversubscribe --bind-to none \
        ./build/benchmark_broadcast \
        torus_3d "$COUNT" "$CHUNK" \
        "$WARMUPS" "$REPETITIONS" local_oversubscribed

done

# 4. Benchmark Hypercube:
for CHUNK in "${CHUNK_SIZES[@]}"; do

    mpirun -np 8 --map-by core --bind-to core \
        ./build/benchmark_broadcast \
        hypercube "$COUNT" "$CHUNK" \
        "$WARMUPS" "$REPETITIONS" local_core

done

echo "All local benchmarks completed."