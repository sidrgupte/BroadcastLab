#include <iostream>
#include <mpi.h>

#include "topology.hh"

int main(int argc, char**argv){
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    std::cout << "Rank " << rank << "/" << size << "\n";

    auto print_neighbours = [](int nx, int ny, int nz, std::vector<int> vertices){
        Topology torus_3d = create_torus_3d(nx, ny, nz);
        for(auto vertex: vertices){
            std::cout << "Vertex " << vertex << " | Nbrs: " << torus_3d.neighbours[vertex][0] << ", " << torus_3d.neighbours[vertex][1] << ", " << torus_3d.neighbours[vertex][2] << ", " << torus_3d.neighbours[vertex][3] << ", " << torus_3d.neighbours[vertex][4] << ", " << torus_3d.neighbours[vertex][5] << "\n";
        }
        std::cout << "\n";
    };

    {
        std::cout << "===== Testing (4x4x4) =====\n";
        int nx{4}, ny{4}, nz{4};
        std::vector<int> vertices{0, 63};
        print_neighbours(nx, ny, nz, vertices);
    }

    {
        std::cout << "===== Testing (3x4x5) =====\n";
        int nx{3}, ny{4}, nz{5};
        std::vector<int> vertices{0, 59};
        print_neighbours(nx, ny, nz, vertices);
    }

    



    MPI_Finalize();
}