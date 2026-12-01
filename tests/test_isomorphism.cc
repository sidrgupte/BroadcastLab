#include <iostream>
#include <mpi.h>
#include <cmath>

#include "topology.hh"

bool test_bijectivity(){

    for(int vertex{0}; vertex < 64; ++vertex){

        // 1. torus -> hypercube -> torus:
        int hypercube_id = torus_to_hypercube(vertex);
        int torus_id = hypercube_to_torus(hypercube_id);

        if(torus_id != vertex){
            std::cerr << "Torus mapping failed at vertex " << vertex << ".\n";
            return false;
        }

        // 2. hypercube -> torus -> hypercube:
        torus_id = hypercube_to_torus(vertex);
        hypercube_id = torus_to_hypercube(torus_id);

        if(hypercube_id != vertex){
            std::cerr << "Hypercube mapping failed at vertex " << vertex << ".\n";
            return false;
        }
    }
    return true;
}

bool test_adjacency_preservation(
    const std::vector<std::vector<int>>& adj_torus,
    const std::vector<std::vector<int>>& adj_hypercube
){
    constexpr int num_vertices = 64;

    // 1. check matrix dimensions:
    auto is_valid = [num_vertices](const std::vector<std::vector<int>>& matrix){
        if(matrix.size() != static_cast<size_t>(num_vertices)){
            return false;
        }

        for(const auto& row: matrix){
            if(row.size() != static_cast<size_t>(num_vertices)){
                return false;
            }
        }
        return true;
    };

    if((!is_valid(adj_torus)) || (!is_valid(adj_hypercube))){
        std::cerr << "Invalid adjacency matrix dimensions.\n";
        return false;
    }

    // 2. check adjacency preservation:
    for(int i{0}; i < num_vertices; ++i){
        int hi = torus_to_hypercube(i);

        for(int j{0}; j < num_vertices; ++j){
            int hj = torus_to_hypercube(j);

            if(adj_torus[i][j] != adj_hypercube[hi][hj]){
                std::cerr << "Adjacency preservation failed at [" << i << "][" << j << "].\n";
                return false;
            }
        }
    }
    return true;
}

bool test_distance_preservation(
    const std::vector<std::vector<int>>& dist_torus,
    const std::vector<std::vector<int>>& dist_hypercube
){
    constexpr int num_vertices = 64;

    // 1. check matrix dimensions:
    auto is_valid = [num_vertices](const std::vector<std::vector<int>>& matrix){
        if(matrix.size() != static_cast<size_t>(num_vertices)){
            return false;
        }

        for(const auto& row: matrix){
            if(row.size() != static_cast<size_t>(num_vertices)){
                return false;
            }
        }
        return true;
    };

    if((!is_valid(dist_torus)) || (!is_valid(dist_hypercube))){
        std::cerr << "Invalid distance matrix dimensions.\n";
        return false;
    }

    // 2. check distance preservation:
    for(int i{0}; i < num_vertices; ++i){
        int hi = torus_to_hypercube(i);

        for(int j{0}; j < num_vertices; ++j){
            int hj = torus_to_hypercube(j);

            if(dist_torus[i][j] != dist_hypercube[hi][hj]){
                std::cerr << "Distance preservation failed at ["
                          << i << "][" << j << "].\n";
                return false;
            }
        }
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
        std::cout << "===== Testing Bijectivity =====\n";
        std::cout << "(4x4x4) 3D Torus <-> (6 dim) Hypercube\n";

        std::cout << "Pass: " << test_bijectivity() << "\n";
    }

    {
        std::cout << "===== Testing Adjacency Preservation =====\n";
        Topology torus3d = create_torus_3d(4, 4, 4);
        Topology hypercube = create_hypercube(6);

        auto adj_torus = adjacency_matrix(torus3d);
        auto adj_hypercube = adjacency_matrix(hypercube);

        std::cout << "Pass: " << test_adjacency_preservation(adj_torus, adj_hypercube) << "\n";
    }

    {
        std::cout << "===== Testing Distance Preservation =====\n";

        auto dist_torus = distance_matrix_torus_3d(4, 4, 4);
        auto dist_hypercube = distance_matrix_hypercube(6);

        std::cout << "Pass: " << test_distance_preservation(dist_torus, dist_hypercube) << "\n";
    }

    MPI_Finalize();
}