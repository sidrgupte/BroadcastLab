#include <iostream>
#include <vector>
#include <algorithm>
#include <mpi.h>

#include <topology.hh>
#include <mpi_utils.hh>

bool test_graph_comm(const Topology& topology, MPI_Comm base_comm){

    MPI_Comm graph_comm = create_graph_comm(topology, base_comm);
    bool pass{true};

    // 1. check rank preservation:
    int base_rank, graph_rank;

    MPI_Comm_rank(base_comm, &base_rank);
    MPI_Comm_rank(graph_comm, &graph_rank);

    if(base_rank != graph_rank){
        std::cerr << "Rank preservation failed.\n";
        pass = false;
    }

    // 2. check graph dimensions:
    int num_nodes, num_edges;
    MPI_Graphdims_get(graph_comm, &num_nodes, &num_edges);

    int expected_edges{0};

    for(const auto& neighbours: topology.neighbours){
        expected_edges += static_cast<int>(neighbours.size());
    }

    if(num_nodes != topology.num_vertices){
        std::cerr << "Incorrect number of vertices.\n";
        pass = false;
    }

    if(num_edges != expected_edges){
        std::cerr << "Incorrect number of adjacency entries.\n";
        pass = false;
    }

    // 3. check degree:
    int degree;
    MPI_Graph_neighbors_count(graph_comm, graph_rank, &degree);

    if(degree != static_cast<int>(topology.neighbours[graph_rank].size())){
        std::cerr << "Incorrect degree at rank " << graph_rank << ".\n";
        pass = false;
    }

    // 4. check neighbours:
    std::vector<int> neighbours(degree);

    MPI_Graph_neighbors(
        graph_comm,
        graph_rank,
        degree,
        neighbours.data()
    );

    auto expected_neighbours = topology.neighbours[graph_rank];

    std::sort(neighbours.begin(), neighbours.end());
    std::sort(expected_neighbours.begin(), expected_neighbours.end());

    if(neighbours != expected_neighbours){
        std::cerr << "Incorrect neighbours at rank " << graph_rank << ".\n";
        pass = false;
    }

    // 5. release communicator:
    MPI_Comm_free(&graph_comm);

    if(graph_comm != MPI_COMM_NULL){
        std::cerr << "Communicator release failed.\n";
        pass = false;
    }
    return pass;
}


int main(int argc, char** argv){

    MPI_Init(&argc, &argv);

    int rank, size;

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if(size != 8){
        if(rank == 0){
            std::cerr << "This test requires 8 MPI processes.\n";
        }
        MPI_Finalize();
        return 1;
    }

    Topology hypercube = create_hypercube(3);

    bool pass = test_graph_comm(hypercube, MPI_COMM_WORLD);

    std::cout << "Rank " << rank << "/" << size << " | Pass: " << pass << "\n";

    int local_pass = static_cast<int>(pass);
    int global_pass;

    MPI_Allreduce(
        &local_pass,
        &global_pass,
        1,
        MPI_INT,
        MPI_MIN,
        MPI_COMM_WORLD
    );

    if(rank == 0){
        std::cout << "===== Testing MPI Graph Communicator =====\n";
        std::cout << "3-dimensional Hypercube\n";
        std::cout << "Overall Pass: " << global_pass << "\n";
    }

    MPI_Finalize();

    return global_pass ? 0 : 1;
}