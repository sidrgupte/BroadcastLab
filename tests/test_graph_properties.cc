#include <iostream>
#include <mpi.h>
#include <cmath>

#include "topology.hh"

bool test_graph_properties(
    const GraphProperties& properties,
    int expected_degree,
    int expected_diameter,
    double expected_average_distance
){
    constexpr double tol = 1e-12;

    // 1. degree:
    if(properties.degree != expected_degree){
        std::cerr << "Incorrect degree.\n";
        return false;
    }

    // 2. diameter:
    if(properties.diameter != expected_diameter){
        std::cerr << "Incorrect diameter.\n";
        return false;
    }

    // 3. average shortest distance:
    if(!std::isfinite(properties.average_distance) ||
       std::abs(properties.average_distance - expected_average_distance) > tol){
        std::cerr << "Incorrect average shortest distance.\n";
        return false;
    }

    return true;
}

int main(int argc, char**argv){
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    std::cout << "Rank " << rank << "/" << size << "\n";

    {
        std::cout << "===== Testing (8x8) 2D Torus =====\n";
        Topology torus2d = create_torus_2d(8, 8);
        auto dist = distance_matrix_torus_2d(8, 8);
        auto properties = compute_graph_properties(dist, torus2d);
        bool pass = test_graph_properties(properties, 4, 8, 256.0/63.0);

        std::cout << "Pass: " << pass << "\n";
    }

    {
        std::cout << "===== Testing (4x4x4) 3D Torus =====\n";
        Topology torus3d = create_torus_3d(4, 4, 4);
        auto dist = distance_matrix_torus_3d(4, 4, 4);
        auto properties = compute_graph_properties(dist, torus3d);
        bool pass = test_graph_properties(properties, 6, 6, 192.0/63.0);

        std::cout << "Pass: " << pass << "\n";
    }

    {
        std::cout << "===== Testing (6 dim) Hypercube =====\n";
        Topology hypercube = create_hypercube(6);
        auto dist = distance_matrix_hypercube(6);
        auto properties = compute_graph_properties(dist, hypercube);
        bool pass = test_graph_properties(properties, 6, 6, 192.0/63.0);

        std::cout << "Pass: " << pass << "\n";
    }

    MPI_Finalize();
}