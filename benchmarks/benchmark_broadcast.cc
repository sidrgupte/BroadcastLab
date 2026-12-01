#include <iostream>
#include <vector>
#include <string>
#include <stdexcept>
#include <mpi.h>

#include <algorithm>
#include <numeric>
#include <cmath>

#include <fstream>
#include <filesystem>
#include <iomanip>
#include <chrono>
#include <random>

#include "topology.hh"
#include "schedule.hh"
#include "broadcast.hh"
#include "mpi_utils.hh"


struct TimingStats{
    double median;
    double mean;
    double stddev;
    double iqr;
};

TimingStats compute_timing_stats(
    const std::vector<double>& timings){

    if(timings.empty()){
        throw std::invalid_argument("Timing vector is empty.");
    }

    int n = static_cast<int>(timings.size());

    // 1. Sort the timing measurements:
    std::vector<double> sorted = timings;
    std::sort(sorted.begin(), sorted.end());

    // 2. Calculate quantiles using linear interpolation:
    auto quantile = [&](double q){

        double pos = q*(n-1);
        int lower = static_cast<int>(std::floor(pos));
        int upper = static_cast<int>(std::ceil(pos));

        double weight = pos-lower;

        return sorted[lower] +
               weight*(sorted[upper]-sorted[lower]);
    };

    TimingStats stats{};

    // 3. Calculate median:
    stats.median = quantile(0.5);

    // 4. Calculate mean:
    stats.mean = std::accumulate(
        timings.begin(), timings.end(), 0.0
    )/n;

    // 5. Calculate sample standard deviation:
    double sum_sq{0.0};

    for(double t: timings){
        double diff = t-stats.mean;
        sum_sq += diff*diff;
    }

    if(n > 1){
        stats.stddev = std::sqrt(sum_sq/(n-1));
    }

    // 6. Calculate interquartile range:
    stats.iqr = quantile(0.75)-quantile(0.25);

    return stats;
}

struct BenchmarkConfig{
    std::string run_id;
    std::string topology;
    std::string placement;
    int processes;
    int count;
    int chunk_size;
    int warmups;
    int repetitions;
};

std::string generate_run_id(){

    auto now = std::chrono::system_clock::now();

    auto timestamp = std::chrono::duration_cast<
        std::chrono::nanoseconds>(
            now.time_since_epoch()
        ).count();

    std::random_device rd;

    return std::to_string(timestamp) + "_" +
           std::to_string(rd());
}

void save_raw_timings(
    const BenchmarkConfig& config,
    const std::string& method,
    const std::vector<double>& timings){

    const std::string filename =
        "results/benchmark/raw_timings.csv";

    bool write_header =
        !std::filesystem::exists(filename) ||
        std::filesystem::file_size(filename) == 0;

    std::ofstream file(filename, std::ios::app);

    if(!file){
        throw std::runtime_error("Cannot open " + filename);
    }

    if(write_header){
        file << "run_id,topology,processes,placement,method,"
             << "count,chunk_size,warmups,repetitions,"
             << "repetition,time_s\n";
    }

    file << std::setprecision(17);

    for(int i{0}; i < config.repetitions; ++i){

        file << config.run_id << ","
             << config.topology << ","
             << config.processes << ","
             << config.placement << ","
             << method << ","
             << config.count << ","
             << config.chunk_size << ","
             << config.warmups << ","
             << config.repetitions << ","
             << i+1 << ","
             << timings[i] << "\n";
    }

    file.close();

    if(!file){
        throw std::runtime_error("Cannot write " + filename);
    }
}

void save_summary(
    const BenchmarkConfig& config,
    const std::string& method,
    const TimingStats& stats,
    double speedup,
    double bandwidth){

    const std::string filename =
        "results/benchmark/summary.csv";

    bool write_header =
        !std::filesystem::exists(filename) ||
        std::filesystem::file_size(filename) == 0;

    std::ofstream file(filename, std::ios::app);

    if(!file){
        throw std::runtime_error("Cannot open " + filename);
    }

    if(write_header){
        file << "run_id,topology,processes,placement,method,"
             << "count,chunk_size,warmups,repetitions,"
             << "median_s,mean_s,stddev_s,iqr_s,"
             << "speedup,bandwidth_gbps\n";
    }

    file << std::setprecision(17);

    file << config.run_id << ","
         << config.topology << ","
         << config.processes << ","
         << config.placement << ","
         << method << ","
         << config.count << ","
         << config.chunk_size << ","
         << config.warmups << ","
         << config.repetitions << ","
         << stats.median << ","
         << stats.mean << ","
         << stats.stddev << ","
         << stats.iqr << ","
         << speedup << ","
         << bandwidth << "\n";

    file.close();

    if(!file){
        throw std::runtime_error("Cannot write " + filename);
    }
}

std::vector<double> benchmark_method(
    const std::string& method,
    double* buffer,
    int count,
    const BroadcastSchedule& schedule,
    MPI_Comm graph_comm,
    int chunk_size,
    int warmups,
    int repetitions){

    if(method != "mpi" && method != "unchunked" &&
       method != "pipelined"){
        throw std::invalid_argument("Invalid broadcast method.");
    }

    int rank;
    MPI_Comm_rank(graph_comm, &rank);

    std::vector<double> timings;

    if(rank == 0){
        timings.reserve(repetitions);
    }

    // 1. Select the broadcast method:
    auto execute_broadcast = [&](){

        if(method == "mpi"){
            MPI_Bcast(buffer, count, MPI_DOUBLE, 0, graph_comm);
        }
        else if(method == "unchunked"){
            my_bcast(buffer, count, schedule, graph_comm);
        }
        else{
            my_bcast_pipelined(buffer, count, schedule,
                              graph_comm, chunk_size);
        }
    };

    // 2. Perform warm-up runs:
    for(int i{0}; i < warmups; ++i){
        MPI_Barrier(graph_comm);
        execute_broadcast();
    }

    // 3. Perform measured repetitions:
    for(int i{0}; i < repetitions; ++i){

        MPI_Barrier(graph_comm);

        double start = MPI_Wtime();

        execute_broadcast();

        double end = MPI_Wtime();

        double local_time = end - start;
        double global_time{0.0};

        MPI_Reduce(&local_time, &global_time, 1,
                   MPI_DOUBLE, MPI_MAX, 0, graph_comm);

        if(rank == 0){
            timings.push_back(global_time);
        }
    }

    return timings;
}

void save_rank_placement(
    const BenchmarkConfig& config,
    MPI_Comm graph_comm){

    int rank, size;
    MPI_Comm_rank(graph_comm, &rank);
    MPI_Comm_size(graph_comm, &size);

    char hostname[MPI_MAX_PROCESSOR_NAME]{};
    int name_length;

    MPI_Get_processor_name(hostname, &name_length);

    std::vector<char> hostnames;

    if(rank == 0){
        hostnames.resize(size*MPI_MAX_PROCESSOR_NAME);
    }

    MPI_Gather(
        hostname, MPI_MAX_PROCESSOR_NAME, MPI_CHAR,
        hostnames.data(), MPI_MAX_PROCESSOR_NAME, MPI_CHAR,
        0, graph_comm
    );

    if(rank == 0){

        const std::string filename =
            "results/benchmark/rank_placement.csv";

        bool write_header =
            !std::filesystem::exists(filename) ||
            std::filesystem::file_size(filename) == 0;

        std::ofstream file(filename, std::ios::app);

        if(!file){
            throw std::runtime_error("Cannot open " + filename);
        }

        if(write_header){
            file << "run_id,topology,processes,placement,"
                 << "rank,hostname\n";
        }

        for(int r{0}; r < size; ++r){

            file << config.run_id << ","
                 << config.topology << ","
                 << config.processes << ","
                 << config.placement << ","
                 << r << ","
                 << hostnames.data()+r*MPI_MAX_PROCESSOR_NAME
                 << "\n";
        }

        file.close();

        if(!file){
            throw std::runtime_error("Cannot write " + filename);
        }
    }
}

int main(int argc, char** argv){

    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // 1. Validate command-line arguments:
    if(argc != 6 && argc != 7){
        if(rank == 0){
            std::cerr << "Usage: benchmark_broadcast "
                      << "<topology> <count> <chunk_size> "
                      << "<warmups> <repetitions> [placement]\n";
        }

        MPI_Finalize();
        return 1;
    }

    std::string topology_name = argv[1];
    std::string placement = (argc == 7) ? argv[6] : "local";

    int count, chunk_size, warmups, repetitions;

    try{
        count = std::stoi(argv[2]);
        chunk_size = std::stoi(argv[3]);
        warmups = std::stoi(argv[4]);
        repetitions = std::stoi(argv[5]);

        if(count <= 0 || chunk_size <= 0 ||
           warmups < 0 || repetitions <= 0){
            throw std::invalid_argument("Invalid benchmark parameters.");
        }
    }
    catch(const std::exception& e){
        if(rank == 0){
            std::cerr << e.what() << "\n";
        }

        MPI_Finalize();
        return 1;
    }

    // 2. Construct topology and broadcast schedule:
    Topology topology;
    BroadcastSchedule schedule;

    if(topology_name == "torus_2d" && size == 9){

        topology = create_torus_2d(3, 3);
        schedule = build_torus_2d_schedule(3, 3);
    }
    else if(topology_name == "torus_2d" && size == 64){

        topology = create_torus_2d(8, 8);
        schedule = build_torus_2d_schedule(8, 8);
    }
    else if(topology_name == "torus_3d" && size == 27){

        topology = create_torus_3d(3, 3, 3);
        schedule = build_torus_3d_schedule(3, 3, 3);
    }
    else if(topology_name == "torus_3d" && size == 64){

        topology = create_torus_3d(4, 4, 4);
        schedule = build_torus_3d_schedule(4, 4, 4);
    }
    else if(topology_name == "hypercube" && size == 8){

        topology = create_hypercube(3);
        schedule = build_hypercube_schedule(3);
    }
    else if(topology_name == "hypercube" && size == 64){

        topology = create_hypercube(6);
        schedule = build_hypercube_schedule(6);
    }
    else{
        if(rank == 0){
            std::cerr << "Invalid topology or number of processes.\n";
            std::cerr << "2D Torus: 9 or 64 processes.\n";
            std::cerr << "3D Torus: 27 or 64 processes.\n";
            std::cerr << "Hypercube: 8 or 64 processes.\n";
        }

        MPI_Finalize();
        return 1;
    }

    // 3. Create graph communicator:
    MPI_Comm graph_comm = create_graph_comm(
        topology, MPI_COMM_WORLD
    );

    // 4. Allocate and initialize the message buffer:
    std::vector<double> buffer(count, 0.0);

    if(rank == 0){
        for(int i{0}; i < count; ++i){
            buffer[i] = i + 1.0;
        }
    }

    // 5. Display benchmark configuration:
    if(rank == 0){
        std::cout << "===== BroadcastLab Benchmark =====\n";
        std::cout << "Topology: " << topology_name << "\n";
        std::cout << "Processes: " << size << "\n";
        std::cout << "Message size: " << count << " doubles\n";
        std::cout << "Message bytes: " << buffer.size() * sizeof(double) << "\n";
        std::cout << "Chunk size: " << chunk_size << "\n";
        std::cout << "Warmups: " << warmups << "\n";
        std::cout << "Repetitions: " << repetitions << "\n";
    }

    // 6. Benchmark all three broadcast methods:
    BenchmarkConfig config{};
    if(rank == 0){

        try{
            std::filesystem::create_directories(
                "results/benchmark"
            );

            config.run_id = generate_run_id();
            config.topology = topology_name;
            config.placement = placement;
            config.processes = size;
            config.count = count;
            config.chunk_size = chunk_size;
            config.warmups = warmups;
            config.repetitions = repetitions;
        }
        catch(const std::exception& e){
            std::cerr << e.what() << "\n";
            MPI_Abort(graph_comm, 1);
        }
    }

    const std::vector<std::string> methods{
        "mpi",
        "unchunked",
        "pipelined"
    };

    double baseline_time{0.0};

    try{
        save_rank_placement(config, graph_comm);
    }
    catch(const std::exception& e){
        std::cerr << e.what() << "\n";
        MPI_Abort(graph_comm, 1);
    }

    for(const auto& method: methods){

        std::vector<double> timings = benchmark_method(
            method, buffer.data(), count, schedule,
            graph_comm, chunk_size, warmups, repetitions
        );

        if(rank == 0){

            TimingStats stats = compute_timing_stats(timings);

            if(method == "mpi"){
                baseline_time = stats.median;
            }

            double speedup = baseline_time/stats.median;

            double bandwidth =
                (static_cast<double>(count)*sizeof(double))/
                (1e9*stats.median);

            std::cout << "\n===== " << method << " =====\n";

            std::cout << "Median: " << stats.median*1000.0 << " ms\n";
            std::cout << "Mean: " << stats.mean*1000.0 << " ms\n";
            std::cout << "Stddev: " << stats.stddev*1000.0 << " ms\n";
            std::cout << "IQR: " << stats.iqr*1000.0 << " ms\n";
            std::cout << "Speedup: " << speedup << "\n";
            std::cout << "Effective bandwidth: "
                    << bandwidth << " GB/s\n";

            try{
                save_raw_timings(config, method, timings);

                save_summary(config, method, stats,
                            speedup, bandwidth);
            }
            catch(const std::exception& e){
                std::cerr << e.what() << "\n";
                MPI_Abort(graph_comm, 1);
            }
        }
    }

    // 7. Release graph communicator:
    MPI_Comm_free(&graph_comm);

    MPI_Finalize();

    return 0;
}