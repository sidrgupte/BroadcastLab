#include <iostream>
#include <vector>
#include <string>
#include <utility>
#include <mpi.h>

#include "topology.hh"
#include "schedule.hh"
#include "broadcast.hh"
#include "mpi_utils.hh"

bool test_broadcast_pipelined(const BroadcastSchedule& schedule,
                              MPI_Comm graph_comm,
                              int count,
                              int chunk_size){

    int rank;
    MPI_Comm_rank(graph_comm, &rank);

    std::vector<double> pipelined_buffer(count, -1.0);
    std::vector<double> unchunked_buffer(count, -1.0);
    std::vector<double> mpi_buffer(count, -1.0);

    // 1. Initialize the message on rank 0:
    if(rank == 0){
        for(int i{0}; i < count; ++i){
            pipelined_buffer[i] = i + 1.0;
            unchunked_buffer[i] = i + 1.0;
            mpi_buffer[i] = i + 1.0;
        }
    }

    // 2. Perform pipelined broadcast:
    my_bcast_pipelined(pipelined_buffer.data(), count,
                       schedule, graph_comm, chunk_size);

    // 3. Perform unchunked broadcast:
    my_bcast(unchunked_buffer.data(), count,
             schedule, graph_comm);

    // 4. Perform MPI broadcast:
    MPI_Bcast(mpi_buffer.data(), count, MPI_DOUBLE,
              0, graph_comm);

    // 5. Verify against the original message:
    for(int i{0}; i < count; ++i){
        if(pipelined_buffer[i] != i + 1.0){
            return false;
        }
    }

    // 6. Compare against unchunked broadcast:
    if(pipelined_buffer != unchunked_buffer){
        return false;
    }

    // 7. Compare against MPI_Bcast:
    if(pipelined_buffer != mpi_buffer){
        return false;
    }

    return true;
}

bool test_repeated_broadcast_pipelined(
    const BroadcastSchedule& schedule,
    MPI_Comm graph_comm,
    int count,
    int chunk_size){

    int rank;
    MPI_Comm_rank(graph_comm, &rank);

    std::vector<double> buffer(count, -1.0);
    constexpr int num_repetitions = 10;

    bool all_passed{true};

    for(int iter{0}; iter < num_repetitions; ++iter){

        if(rank == 0){
            for(int i{0}; i < count; ++i){
                buffer[i] = static_cast<double>(iter) * count + i + 1.0;
            }
        }

        my_bcast_pipelined(buffer.data(), count, schedule,
                          graph_comm, chunk_size);

        for(int i{0}; i < count; ++i){
            double expected = static_cast<double>(iter) * count + i + 1.0;

            if(buffer[i] != expected){
                all_passed = false;
                break;
            }
        }
    }

    return all_passed;
}


int main(int argc, char** argv){

    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if(argc != 2){
        if(rank == 0){
            std::cerr << "Usage: test_broadcast_pipelined <topology>\n";
            std::cerr << "Topologies: torus_2d, torus_3d, hypercube\n";
        }

        MPI_Finalize();
        return 1;
    }

    std::string topology_name = argv[1];

    Topology topology;
    BroadcastSchedule schedule;

    // 1. Construct topology and schedule:
    if(topology_name == "torus_2d" && size == 9){

        topology = create_torus_2d(3, 3);
        schedule = build_torus_2d_schedule(3, 3);
    }
    else if(topology_name == "torus_3d" && size == 27){

        topology = create_torus_3d(3, 3, 3);
        schedule = build_torus_3d_schedule(3, 3, 3);
    }
    else if(topology_name == "hypercube" && size == 8){

        topology = create_hypercube(3);
        schedule = build_hypercube_schedule(3);
    }
    else{
        if(rank == 0){
            std::cerr << "Invalid topology or number of processes.\n";
            std::cerr << "2D Torus requires 9 processes.\n";
            std::cerr << "3D Torus requires 27 processes.\n";
            std::cerr << "Hypercube requires 8 processes.\n";
        }

        MPI_Finalize();
        return 1;
    }

    // 2. Create graph communicator:
    MPI_Comm graph_comm = create_graph_comm(
        topology, MPI_COMM_WORLD
    );

    // 3. Test cases: {count, chunk_size}
    std::vector<std::pair<int, int>> test_cases{
        {1, 1},
        {10, 1},
        {10, 10},
        {10, 20},
        {14, 4},
        {23, 5},
        {1000, 100},
        {1000, 128},
        {100'000, 1000},
        {100'000, 4096},
        {1'000'000, 10'000},
        {1'000'000, 65'536}
    };

    bool all_passed{true};

    // 4. Execute tests:
    for(const auto& [count, chunk_size]: test_cases){

        bool passed = test_broadcast_pipelined(
            schedule, graph_comm, count, chunk_size
        );

        int local_pass = passed ? 1 : 0;
        int global_pass{0};

        MPI_Allreduce(&local_pass, &global_pass, 1,
                      MPI_INT, MPI_MIN, graph_comm);

        if(rank == 0){
            std::cout << "Topology: " << topology_name
                      << ", Processes: " << size
                      << ", Count: " << count
                      << ", Chunk Size: " << chunk_size
                      << ", Passed: " << global_pass << "\n";
        }

        if(!global_pass){
            all_passed = false;
        }
    }

    // 5. Test repeated pipelined broadcasts:
    {
        constexpr int count = 100'000;
        constexpr int chunk_size = 4096;

        bool passed = test_repeated_broadcast_pipelined(
            schedule, graph_comm, count, chunk_size
        );

        int local_pass = passed ? 1 : 0;
        int global_pass{0};

        MPI_Allreduce(&local_pass, &global_pass, 1,
                      MPI_INT, MPI_MIN, graph_comm);

        if(rank == 0){
            std::cout << "Repeated Pipelined Broadcast Test"
                      << ", Count: " << count
                      << ", Chunk Size: " << chunk_size
                      << ", Repetitions: 10"
                      << ", Passed: " << global_pass << "\n";
        }

        if(!global_pass){
            all_passed = false;
        }
    }

    if(rank == 0){
        std::cout << "Overall Pass: " << all_passed << "\n";
    }

    // 6. Release graph communicator:
    MPI_Comm_free(&graph_comm);

    MPI_Finalize();

    return all_passed ? 0 : 1;
}