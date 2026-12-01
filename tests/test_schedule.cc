#include <iostream>
#include <vector>
#include <algorithm>
#include <utility>
#include <tuple>
#include <mpi.h>

#include "schedule.hh"
#include "topology.hh"

bool test_ring_schedule(int n){

    BroadcastSchedule sched = build_ring_schedule(n);

    // 1. Check vector sizes:
    if(sched.parent.size() != static_cast<size_t>(n) ||
       sched.children.size() != static_cast<size_t>(n) ||
       sched.receive_round.size() != static_cast<size_t>(n)){
        return false;
    }

    // 2. Check root:
    if(sched.parent[0] != -1 || sched.receive_round[0] != 0){
        return false;
    }

    // 3. Check total number of rounds:
    if(sched.num_rounds != (n+1)/2){
        return false;
    }

    int num_transmissions{0};
    std::vector<int> receive_count(n, 0);

    for(int vertex{0}; vertex < n; ++vertex){

        // 4. Check receive round:
        if(sched.receive_round[vertex] < 0 ||
           sched.receive_round[vertex] > sched.num_rounds){
            return false;
        }

        std::vector<int> send_count(sched.num_rounds+1, 0);

        for(int child: sched.children[vertex]){

            // 5. Check valid child:
            if(child <= 0 || child >= n){
                return false;
            }

            // 6. Check whether child is a ring neighbour:
            int left = (vertex-1+n) % n;
            int right = (vertex+1) % n;

            if(child != left && child != right){
                return false;
            }

            // 7. Check parent-child consistency:
            if(sched.parent[child] != vertex){
                return false;
            }

            // 8. Check communication dependency:
            int send_round = sched.receive_round[child];

            if(send_round <= sched.receive_round[vertex] ||
               send_round > sched.num_rounds){
                return false;
            }

            // 9. Check one-port sending constraint:
            ++send_count[send_round];

            if(send_count[send_round] > 1){
                return false;
            }

            ++receive_count[child];
            ++num_transmissions;
        }
    }

    // 10. Check that every non-root receives exactly once:
    for(int vertex{1}; vertex < n; ++vertex){
        if(receive_count[vertex] != 1){
            return false;
        }
    }

    // 11. Check total transmissions:
    if(num_transmissions != n-1){
        return false;
    }

    // 12. Check actual completion round:
    int max_round = *std::max_element(
        sched.receive_round.begin(),
        sched.receive_round.end()
    );

    if(max_round != sched.num_rounds){
        return false;
    }

    return true;
}


bool test_schedule(const Topology& topology,
                   const BroadcastSchedule& sched,
                   int expected_rounds){

    int n = topology.num_vertices;

    // 1. Check vector sizes:
    if(sched.parent.size() != static_cast<size_t>(n) ||
       sched.children.size() != static_cast<size_t>(n) ||
       sched.receive_round.size() != static_cast<size_t>(n)){
        return false;
    }

    // 2. Check root:
    if(sched.parent[0] != -1 || sched.receive_round[0] != 0){
        return false;
    }

    // 3. Check total number of rounds:
    if(sched.num_rounds != expected_rounds){
        return false;
    }

    int num_transmissions{0};
    std::vector<int> receive_count(n, 0);

    for(int vertex{0}; vertex < n; ++vertex){

        // 4. Check receive round:
        if(sched.receive_round[vertex] < 0 ||
           sched.receive_round[vertex] > sched.num_rounds){
            return false;
        }

        std::vector<int> send_count(sched.num_rounds+1, 0);
        int previous_round = sched.receive_round[vertex];

        for(int child: sched.children[vertex]){

            // 5. Check valid child:
            if(child <= 0 || child >= n){
                return false;
            }

            // 6. Check topology edge:
            const auto& neighbours = topology.neighbours[vertex];

            if(std::find(neighbours.begin(), neighbours.end(), child)
                == neighbours.end()){
                return false;
            }

            // 7. Check parent-child consistency:
            if(sched.parent[child] != vertex){
                return false;
            }

            // 8. Check communication dependency:
            int send_round = sched.receive_round[child];

            if(send_round <= sched.receive_round[vertex] ||
               send_round > sched.num_rounds){
                return false;
            }

            // 9. Check children ordering:
            if(send_round <= previous_round){
                return false;
            }

            previous_round = send_round;

            // 10. Check one-port sending constraint:
            ++send_count[send_round];

            if(send_count[send_round] > 1){
                return false;
            }

            ++receive_count[child];
            ++num_transmissions;
        }
    }

    // 11. Check unique reception:
    for(int vertex{1}; vertex < n; ++vertex){
        if(receive_count[vertex] != 1){
            return false;
        }
    }

    // 12. Check total transmissions:
    if(num_transmissions != n-1){
        return false;
    }

    // 13. Check actual completion round:
    int max_round = *std::max_element(sched.receive_round.begin(), sched.receive_round.end());

    if(max_round != sched.num_rounds){
        return false;
    }

    return true;
}


bool test_torus_2d_schedule(int nx, int ny){

    Topology topology = create_torus_2d(nx, ny);
    BroadcastSchedule sched = build_torus_2d_schedule(nx, ny);

    int expected_rounds = (nx+1)/2 + (ny+1)/2;

    return test_schedule(topology, sched, expected_rounds);
}


bool test_torus_3d_schedule(int nx, int ny, int nz){

    Topology topology = create_torus_3d(nx, ny, nz);
    BroadcastSchedule sched = build_torus_3d_schedule(nx, ny, nz);

    int expected_rounds = (nx+1)/2 + (ny+1)/2 + (nz+1)/2;

    return test_schedule(topology, sched, expected_rounds);
}


bool test_hypercube_schedule(int num_dims){

    Topology topology = create_hypercube(num_dims);
    BroadcastSchedule sched = build_hypercube_schedule(num_dims);

    int expected_rounds = num_dims;

    return test_schedule(topology, sched, expected_rounds);
}

bool test_schedule_isomorphism(){

    BroadcastSchedule torus_sched = build_torus_3d_schedule(4, 4, 4);
    BroadcastSchedule hc_sched = build_hypercube_schedule(6);

    // 1. Check total communication rounds:
    if(torus_sched.num_rounds != hc_sched.num_rounds){
        return false;
    }

    for(int vertex{0}; vertex < 64; ++vertex){

        int hc_vertex = torus_to_hypercube(vertex);

        // 2. Check parent preservation:
        if(vertex == 0){
            if(torus_sched.parent[vertex] != -1 ||
               hc_sched.parent[hc_vertex] != -1){
                return false;
            }
        }
        else{
            int torus_parent = torus_sched.parent[vertex];
            int hc_parent = torus_to_hypercube(torus_parent);

            if(hc_parent != hc_sched.parent[hc_vertex]){
                return false;
            }
        }

        // 3. Check receive-round preservation:
        if(torus_sched.receive_round[vertex] !=
           hc_sched.receive_round[hc_vertex]){
            return false;
        }

        // 4. Check number of children:
        const auto& torus_children = torus_sched.children[vertex];
        const auto& hc_children = hc_sched.children[hc_vertex];

        if(torus_children.size() != hc_children.size()){
            return false;
        }

        // 5. Check ordered children preservation:
        for(size_t i{0}; i < torus_children.size(); ++i){

            int hc_child = torus_to_hypercube(torus_children[i]);

            if(hc_child != hc_children[i]){
                return false;
            }
        }
    }

    return true;
}

int main(int argc, char** argv){

    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    bool all_passed{true};

    {
        // 1. Ring schedule tests:

        std::vector<int> n_range{3, 4, 5, 8};
        for(int n: n_range){
            bool passed = test_ring_schedule(n);
            std::cout << "Rank " << rank << "/" << size
                      << ", Ring size: " << n
                      << ", Passed: " << passed << "\n";
            if(!passed){
                all_passed = false;
            }
        }
    }

    {
        // 2. 2D torus schedule tests:
        std::vector<std::pair<int, int>> torus_dims{
            {3, 3},
            {3, 4},
            {4, 4},
            {8, 8}
        };
        for(const auto& [nx, ny]: torus_dims){
            bool passed = test_torus_2d_schedule(nx, ny);
            std::cout << "Rank " << rank << "/" << size
                      << ", 2D Torus: " << nx << "x" << ny
                      << ", Passed: " << passed << "\n";
            if(!passed){
                all_passed = false;
            }
        }
    }

    {
        // 3. 3D torus schedule tests:
        std::vector<std::tuple<int, int, int>> torus_dims{
            {3, 3, 3},
            {3, 4, 5},
            {4, 4, 4}
        };
        for(const auto& [nx, ny, nz]: torus_dims){
            bool passed = test_torus_3d_schedule(nx, ny, nz);
            std::cout << "Rank " << rank << "/" << size
                      << ", 3D Torus: " << nx << "x" << ny << "x" << nz
                      << ", Passed: " << passed << "\n";
            if(!passed){
                all_passed = false;
            }
        }
    }

    {
        // 4. Hypercube schedule tests:
        for(int num_dims{1}; num_dims <= 6; ++num_dims){
            bool passed = test_hypercube_schedule(num_dims);
            std::cout << "Rank " << rank << "/" << size
                      << ", Hypercube dimensions: " << num_dims
                      << ", Passed: " << passed << "\n";
            if(!passed){
                all_passed = false;
            }
        }
    }

    {
        // 5. Schedule isomorphism test:
        bool passed = test_schedule_isomorphism();
        std::cout << "Rank " << rank << "/" << size
                << ", Schedule Isomorphism"
                << ", Passed: " << passed << "\n";
        if(!passed){
            all_passed = false;
        }
    }

    // Global pass/fail:
    int local_pass = all_passed ? 1 : 0;
    int global_pass{0};

    MPI_Allreduce(&local_pass, &global_pass, 1, MPI_INT, MPI_MIN, MPI_COMM_WORLD);

    if(rank == 0){
        std::cout << "Overall Pass: " << global_pass << "\n";
    }

    MPI_Finalize();

    return global_pass ? 0 : 1;
}