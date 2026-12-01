#include "schedule.hh"

#include <stdexcept>
#include <algorithm>


BroadcastSchedule build_ring_schedule(int n){
    if(n<3){
        throw std::invalid_argument("Ring should have at least 3 vertices.");
    }

    BroadcastSchedule bcast_sched;

    bcast_sched.parent.resize(n, -1);
    bcast_sched.children.resize(n);
    bcast_sched.receive_round.resize(n, -1);
    bcast_sched.num_rounds = 0;

    bcast_sched.receive_round[0] = 0;

    // forward branch:
    for(int vertex{1}; vertex <= n/2; ++vertex){
        
        bcast_sched.parent[vertex] = vertex - 1;
        bcast_sched.children[vertex-1].push_back(vertex);
        bcast_sched.receive_round[vertex] = vertex;
    }

    // backward branch:
    for(int vertex{n-1}; vertex > n/2; --vertex){
        
        int parent = (vertex + 1) % n;

        bcast_sched.parent[vertex] = parent;
        bcast_sched.children[parent].push_back(vertex);
        bcast_sched.receive_round[vertex] = n - vertex + 1;
    }
    bcast_sched.num_rounds = std::max(n/2, n - n/2);
    return bcast_sched;
}

BroadcastSchedule build_torus_2d_schedule(int nx, int ny){

    if((nx<3) || (ny<3)){
        throw std::invalid_argument("Minimum dimensions should be 3.");
    }

    BroadcastSchedule x_sched = build_ring_schedule(nx);
    BroadcastSchedule y_sched = build_ring_schedule(ny);

    int num_vertices = nx*ny;

    BroadcastSchedule bcast_sched;

    bcast_sched.parent.resize(num_vertices, -1);
    bcast_sched.children.resize(num_vertices);
    bcast_sched.receive_round.resize(num_vertices, -1);
    bcast_sched.receive_round[0] = 0;

    // 1. bcast along x:
    for(int x{1}; x < nx; ++x){

        int vertex = x * ny;
        int parent = x_sched.parent[x] * ny;

        bcast_sched.parent[vertex] = parent;
        bcast_sched.children[parent].push_back(vertex);
        bcast_sched.receive_round[vertex] = x_sched.receive_round[x];
    }

    // 2. bcast along y:
    for(int x{0}; x < nx; ++x){
        for(int y{1}; y < ny; ++y){

            int vertex = x * ny + y;
            int parent = x * ny + y_sched.parent[y];

            bcast_sched.parent[vertex] = parent;
            bcast_sched.children[parent].push_back(vertex);
            bcast_sched.receive_round[vertex] = x_sched.num_rounds + y_sched.receive_round[y];
        }
    }
    bcast_sched.num_rounds = x_sched.num_rounds + y_sched.num_rounds;
    return bcast_sched;
}

BroadcastSchedule build_torus_3d_schedule(int nx, int ny, int nz){

    if((nx<3) || (ny<3) || (nz<3)){
        throw std::invalid_argument("Minimum dimensions should be 3.");
    }

    BroadcastSchedule x_sched = build_ring_schedule(nx);
    BroadcastSchedule y_sched = build_ring_schedule(ny);
    BroadcastSchedule z_sched = build_ring_schedule(nz);

    int num_vertices = nx*ny*nz;

    BroadcastSchedule bcast_sched;

    bcast_sched.parent.resize(num_vertices, -1);
    bcast_sched.children.resize(num_vertices);
    bcast_sched.receive_round.resize(num_vertices, -1);
    bcast_sched.receive_round[0] = 0;

    // 1. bcast along x:
    for(int x{1}; x < nx; ++x){

        int vertex = x * ny * nz;
        int parent = x_sched.parent[x] * ny * nz;

        bcast_sched.parent[vertex] = parent;
        bcast_sched.children[parent].push_back(vertex);
        bcast_sched.receive_round[vertex] =
            x_sched.receive_round[x];
    }

    // 2. bcast along y:
    for(int x{0}; x < nx; ++x){
        for(int y{1}; y < ny; ++y){

            int vertex = x * ny * nz + y * nz;
            int parent = x * ny * nz + y_sched.parent[y] * nz;

            bcast_sched.parent[vertex] = parent;
            bcast_sched.children[parent].push_back(vertex);
            bcast_sched.receive_round[vertex] =
                x_sched.num_rounds + y_sched.receive_round[y];
        }
    }

    // 3. bcast along z:
    for(int x{0}; x < nx; ++x){
        for(int y{0}; y < ny; ++y){
            for(int z{1}; z < nz; ++z){

                int vertex = x * ny * nz + y * nz + z;
                int parent = x * ny * nz + y * nz
                             + z_sched.parent[z];

                bcast_sched.parent[vertex] = parent;
                bcast_sched.children[parent].push_back(vertex);
                bcast_sched.receive_round[vertex] =
                    x_sched.num_rounds + y_sched.num_rounds
                    + z_sched.receive_round[z];
            }
        }
    }

    bcast_sched.num_rounds = x_sched.num_rounds
                           + y_sched.num_rounds
                           + z_sched.num_rounds;

    return bcast_sched;
}

BroadcastSchedule build_hypercube_schedule(int num_dims){

    if(num_dims<1 || num_dims>6){
        throw std::invalid_argument("Dimensions should be between 1 and 6.");
    }

    int num_vertices = 1 << num_dims;

    BroadcastSchedule bcast_sched;

    bcast_sched.parent.resize(num_vertices, -1);
    bcast_sched.children.resize(num_vertices);
    bcast_sched.receive_round.resize(num_vertices, -1);
    bcast_sched.receive_round[0] = 0;

    std::vector<int> bit_order;

    if(num_dims == 6){
        bit_order = {4, 5, 2, 3, 0, 1};
    }
    else{
        for(int k{0}; k < num_dims; ++k){
            bit_order.push_back(k);
        }
    }

    std::vector<int> informed{0};
    informed.reserve(num_vertices);

    for(int k{0}; k < num_dims; ++k){

        int mask = 1 << bit_order[k];
        int num_informed = static_cast<int>(informed.size());

        for(int i{0}; i < num_informed; ++i){

            int parent = informed[i];
            int vertex = parent ^ mask;

            bcast_sched.parent[vertex] = parent;
            bcast_sched.children[parent].push_back(vertex);
            bcast_sched.receive_round[vertex] = k + 1;

            informed.push_back(vertex);
        }
    }

    bcast_sched.num_rounds = num_dims;

    return bcast_sched;
}