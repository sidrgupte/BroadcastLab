#pragma once

#include <vector>

struct BroadcastSchedule{
    std::vector<int> parent;
    std::vector<std::vector<int>> children;
    std::vector<int> receive_round;
    int num_rounds;
};

// functions:
BroadcastSchedule build_ring_schedule(int n);
BroadcastSchedule build_torus_2d_schedule(int nx, int ny);
BroadcastSchedule build_torus_3d_schedule(int nx, int ny, int nz);
BroadcastSchedule build_hypercube_schedule(int num_dims);