#include <iostream>
#include <mpi.h>

#include "topology.hh"

int main(int argc, char**argv){
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    std::cout << "Rank " << rank << "/" << size << "\n";

    auto print_neighbours = [](int num_dims, std::vector<int> vertices){
        Topology torus_3d = create_hypercube(num_dims);
        for(auto vertex: vertices){
            std::cout << "Vertex " << vertex << " | Nbrs: ";
            for(size_t i{0};i<torus_3d.neighbours[vertex].size(); ++i){
                std::cout << torus_3d.neighbours[vertex][i] << " ";
            }
            std::cout << "\n";
        }      
        std::cout << "\n";
    };

    {
        std::cout << "===== Testing (3 dim hypercube) =====\n";
        int num_dims{3};
        std::vector<int> vertices{0, 7};
        print_neighbours(num_dims, vertices);
    }

    {
        std::cout << "===== Testing (6 dim hypercube) =====\n";
        int num_dims{6};
        std::vector<int> vertices{0, 63};
        print_neighbours(num_dims, vertices);
    }

    



    MPI_Finalize();
}