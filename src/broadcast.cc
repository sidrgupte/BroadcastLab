#include "broadcast.hh"

#include <stdexcept>
#include <algorithm>

void my_bcast(double* buffer, int count, const BroadcastSchedule& schedule, MPI_Comm graph_comm){

    if(count < 0){
        throw std::invalid_argument("Count cannot be negative.");
    }
    
    int rank;
    MPI_Comm_rank(graph_comm, &rank);
    MPI_Request req;

    // receive: all ranks except rank 0
    if(rank!=0){
        int parent = schedule.parent[rank];

        MPI_Irecv(buffer, count, MPI_DOUBLE, parent, 0, graph_comm, &req);
        MPI_Wait(&req, MPI_STATUS_IGNORE);
    }

    // send: all ranks
    const std::vector<int>& send_to = schedule.children[rank];
    for(int child: send_to){
        MPI_Isend(buffer, count, MPI_DOUBLE, child, 0, graph_comm, &req);
        MPI_Wait(&req, MPI_STATUS_IGNORE);
    }   
}

void my_bcast_pipelined(double* buffer, int count, const BroadcastSchedule& schedule, MPI_Comm graph_comm, int chunk_size){

    if(chunk_size <= 0){
        throw std::invalid_argument("Chunk size should be greater than 0.");
    }

    if(count < 0){
        throw std::invalid_argument("Count cannot be negative.");
    }

    int rank;
    MPI_Comm_rank(graph_comm, &rank);

    MPI_Request req;
    const std::vector<int>& send_to = schedule.children[rank];

    for(int offset{0}; offset < count;){
        int current_count = std::min(chunk_size, count - offset);

         // receive: all ranks except rank 0
        if(rank!=0){
            int parent = schedule.parent[rank];

            MPI_Irecv(buffer+offset, current_count, MPI_DOUBLE, parent, 0, graph_comm, &req);
            MPI_Wait(&req, MPI_STATUS_IGNORE);
        }

        // send: all ranks
        for(int child: send_to){
            MPI_Isend(buffer+offset, current_count, MPI_DOUBLE, child, 0, graph_comm, &req);
            MPI_Wait(&req, MPI_STATUS_IGNORE);
        }   
        offset += current_count;
    }
}
