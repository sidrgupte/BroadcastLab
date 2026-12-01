#pragma once

#include <vector>

struct Topology{
    int num_vertices;
    std::vector<std::vector<int>> neighbours;
};

struct GraphProperties{
    int degree;
    int diameter;
    double average_distance;
};

// functions:
Topology create_torus_2d(int nx, int ny);
Topology create_torus_3d(int nx, int ny, int nz);
Topology create_hypercube(int num_dims);

std::vector<std::vector<int>> adjacency_matrix(const Topology& topology);

std::vector<std::vector<int>> distance_matrix_torus_2d(int nx, int ny);
std::vector<std::vector<int>> distance_matrix_torus_3d(int nx, int ny, int nz);
std::vector<std::vector<int>> distance_matrix_hypercube(int num_dims);
std::vector<std::vector<int>> distance_matrix_bfs(const Topology& topology);

GraphProperties compute_graph_properties(const std::vector<std::vector<int>>& distance_matrix, const Topology& topology);

int torus_to_hypercube(int vertex_id);
int hypercube_to_torus(int vertex_id);

