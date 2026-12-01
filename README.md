# BroadcastLab

Topology-aware broadcast algorithms for distributed-memory parallel computing using C++20 and MPI.

Developed as Project 5 for the Parallel Computing course at Stony Brook University.

## Overview

BroadcastLab investigates how network topology, message size, message pipelining and physical process placement affect broadcast performance.

The project implements custom broadcast algorithms and compares their performance against `MPI_Bcast` through experiments on a local workstation and the [SeaWulf](https://rci.stonybrook.edu/hpc/clusters/seawulf) HPC cluster.

## Network Topologies

Three 64-node networks are studied:

| Topology | Nodes | Degree | Diameter | Average Distance |
|---|---:|---:|---:|---:|
| 8 × 8 Torus | 64 | 4 | 8 | 4.0635 |
| 4 × 4 × 4 Torus | 64 | 6 | 6 | 3.0476 |
| 6D Hypercube | 64 | 6 | 6 | 3.0476 |

The project also establishes and computationally verifies the graph isomorphism between the 3D torus and the 6D hypercube using Gray-code mapping.

## Features

- Topology construction and graph property computation.
- Adjacency and distance matrix generation.
- Topology-specific broadcast schedule construction.
- MPI graph communicators.
- Custom broadcasts using nonblocking point-to-point MPI operations.
- Chunked and pipelined broadcasting.
- Correctness tests and performance benchmarks.
- Physical rank-placement and inter-node communication analysis.
- Interactive browser-based presentation with live MPI benchmarking.

## Broadcast Algorithms

| Topology | Strategy |
|---|---|
| 2D Torus | Dimension-by-dimension ring broadcasting |
| 3D Torus | Three-stage dimension-by-dimension broadcasting |
| Hypercube | Recursive doubling |

Each custom algorithm has an unchunked and a pipelined implementation.

## Experimental Results

The SeaWulf experiments cover:

- 64 MPI processes distributed across one, two and four compute nodes.
- Messages containing 1 million, 10 million and 100 million doubles.
- Five chunk sizes ranging from 32 KiB to 8 MiB.
- Contiguous and interleaved physical rank placements.
- 81 benchmark configurations and 2,430 timed measurements.

### Execution Time

![Execution time](figures/execution_time_dark.svg)

### Pipelining Performance

![Pipelining performance](figures/pipeline_heatmap_dark.svg)

### Physical Rank Placement

![Rank placement](figures/rank_placement_dark.svg)

### Key Findings

- The 2D torus showed the most consistent improvement from pipelining.
- Pipelining reduced execution time by up to 37.6% in the single-node experiments.
- Graph isomorphism does not necessarily imply identical communication performance.
- Physical rank placement significantly affects inter-node communication and execution time.
- No single chunk size was optimal across all configurations.

## Repository Structure

```
BroadcastLab/
├── analysis/       # Experimental data analysis
├── benchmarks/     # MPI performance benchmarks
├── figures/        # Generated scientific figures
├── include/        # C++ headers
├── plots/          # Gnuplot scripts
├── presentation/   # Interactive scientific presentation
├── report/         # Technical report and presentation PDF
├── results/        # Experimental and topology data
├── scripts/        # Benchmark and validation scripts
├── src/            # C++ implementations
├── tests/          # Correctness tests
└── CMakeLists.txt
```

## Dependencies

### Core

- C++20-compatible compiler
- CMake 3.20 or later
- MPI with C++ support
- Linux or a compatible Unix environment

Open MPI was used for development and benchmarking.

### Optional

- Python 3 and Flask for the interactive presentation
- Jupyter Notebook for experimental analysis
- Gnuplot for generating figures
- LaTeX for compiling the technical report

## Building

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

## Correctness Tests

### Topology and Mathematical Tests

```bash
for test in torus2d torus3d hypercube adjacency distance \
            graph_properties isomorphism schedule; do
    mpirun -np 1 "./build/test_${test}"
done
```

### MPI Graph Communicator

```bash
mpirun --oversubscribe -np 8 ./build/test_mpi_utils
```

### Broadcast Correctness

```bash
for test in test_broadcast test_broadcast_pipelined; do
    mpirun --oversubscribe -np 9  "./build/$test" torus_2d
    mpirun --oversubscribe -np 27 "./build/$test" torus_3d
    mpirun --oversubscribe -np 8  "./build/$test" hypercube
done
```

## Benchmarking

The benchmark executable accepts the following arguments:

```text
benchmark_broadcast <topology> <count> <chunk_size>
                    <warmups> <repetitions> <placement>
```

Both message count and chunk size are expressed in doubles.

For example:

```bash
mpirun --oversubscribe -np 8 \
    ./build/benchmark_broadcast \
    hypercube 1000000 16384 3 10 local
```

To execute the local benchmark suite:

```bash
bash scripts/benchmark_local.sh
```

The supplied script assumes Open MPI and at least nine available physical CPU cores for its core-bound experiments.

Benchmark results are written to `results/benchmark/`. Preserve the supplied experimental data before running new benchmarks.

## Interactive Presentation

The project includes an interactive scientific presentation featuring:

- 2D and 3D network visualizations.
- Adjacency and distance matrix heatmaps.
- Interactive graph isomorphism verification.
- Animated broadcast and pipeline schedules.
- Experimental performance comparisons.
- Live MPI benchmarking and animated performance replay.

### Running the Presentation

Build the C++ project first, then run:

```bash
cd presentation
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
python app.py
```

Open:

http://127.0.0.1:5000

The JavaScript libraries are included locally, allowing the presentation to operate offline after its Python dependencies have been installed.

The live benchmark results depend on the host machine and are distinct from the SeaWulf experimental results.

### Standalone Presentation

The presentation can run without compiling the C++ project.
All 42 precomputed benchmark configurations are included in
the repository, allowing the Broadcast Race to replay measured
results without MPI.

Only Python and the dependencies listed in
`presentation/requirements.txt` are required.

MPI and a compiled C++ benchmark executable are required only
when running fresh benchmarks.

## Documentation

- [Technical Report](report/BroadcastLab_Report.pdf)
- [Presentation PDF](report/BroadcastLab_Presentation.pdf)
- [LaTeX Source](report/main.tex)
- [Experimental Analysis](analysis/seawulf_analysis.ipynb)

## Future Work

- Hamiltonian path-based broadcast pipelines.
- Analytical chunk-size optimization.
- Topology-aware physical rank placement.
- Heterogeneous communication cost models.
- Applications to distributed Monte Carlo portfolio pricing.

## AI Disclosure

AI assistance was used in generating the interactive presentation and in  debugging.

## Third-Party Libraries

The interactive presentation uses the following libraries:

- KaTeX 0.16.22
- Plotly.js 3.0.1
- Three.js r174

Their respective license notices are included in `presentation/assets/vendor/`.
