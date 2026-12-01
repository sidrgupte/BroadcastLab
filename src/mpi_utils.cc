#include "mpi_utils.hh"

#include <stdexcept>
#include <vector>

MPI_Comm create_graph_comm(const Topology& topology, MPI_Comm base_comm){
    
    int size;
    MPI_Comm_size(base_comm, &size);

    int num_vertices = topology.num_vertices;
    if(size != num_vertices){
        throw std::invalid_argument("Number of processes not equal to the number of vertices.\n");
    }

    std::vector<int> index(num_vertices, 0);
    std::vector<int> edges;

    for(int vertex{0}; vertex<num_vertices; ++vertex){
        edges.insert(edges.end(), topology.neighbours[vertex].begin(), topology.neighbours[vertex].end());
        index[vertex] = static_cast<int>(edges.size());
    }

    MPI_Comm graph_comm = MPI_COMM_NULL;
    MPI_Graph_create(
        base_comm,
        num_vertices,
        index.data(),
        edges.data(),
        0,
        &graph_comm
    );

    return graph_comm;
}