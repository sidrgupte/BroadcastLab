#include <iostream>
#include <mpi.h>

#include "topology.hh"

int main(int argc, char**argv){
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    std::cout << "Rank " << rank << "/" << size << "\n";

    auto print_neighbours = [](int nx, int ny, std::vector<int> vertices){
        Topology torus_2d = create_torus_2d(nx, ny);
        for(auto vertex: vertices){
            std::cout << "Vertex " << vertex << " | Nbrs: " << torus_2d.neighbours[vertex][0] << ", " << torus_2d.neighbours[vertex][1] << ", " << torus_2d.neighbours[vertex][2] << ", " << torus_2d.neighbours[vertex][3] << "\n";
        }
        std::cout << "\n";
    };

    {
        std::cout << "===== Testing (4x4) =====\n";
        int nx{4}, ny{4};
        std::vector<int> vertices{0, 15};
        print_neighbours(nx, ny, vertices);
    }

    {
        std::cout << "===== Testing (3x4) =====\n";
        int nx{3}, ny{4};
        std::vector<int> vertices{0, 11};
        print_neighbours(nx, ny, vertices);
    }

    



    MPI_Finalize();
}