#include "topology.hh"

#include <stdexcept>
#include <cmath>
#include <array>
#include <bit>
#include <queue>
#include <algorithm>
#include <cstdlib>

// ============================ TOPOLOGY 1: 2D Torus ============================
Topology create_torus_2d(int nx, int ny){
    if((nx<3) || (ny<3)){
        throw std::invalid_argument("Minimum dimensions should be 3.");
    }

    Topology topology;
    topology.num_vertices = nx*ny;
    topology.neighbours.resize(topology.num_vertices);

    auto get_vertex = [ny](int x, int y){
        return x*ny + y;
    };

    for(int x{0}; x < nx; ++x){
        for(int y{0}; y < ny; ++y){
            int vertex = get_vertex(x,y);

            std::array<int, 2> left    = {(x-1 + nx)%nx, y};
            std::array<int, 2> right   = {(x+1)%nx, y};
            std::array<int, 2> top     = {x, (y-1+ny)%ny};
            std::array<int, 2> bottom  = {x, (y+1)%ny};

            int left_vertex = get_vertex(left[0], left[1]);
            int right_vertex = get_vertex(right[0], right[1]);
            int top_vertex = get_vertex(top[0], top[1]);
            int bottom_vertex = get_vertex(bottom[0], bottom[1]);

            topology.neighbours[vertex] = {left_vertex, right_vertex, top_vertex, bottom_vertex};
        }
    }
    return topology;
}

// ============================ TOPOLOGY 2: 3D Torus ============================
Topology create_torus_3d(int nx, int ny, int nz){
    if((nx<3) || (ny<3) || (nz<3)){
        throw std::invalid_argument("Minimum dimensions should be 3.");
    }

    Topology topology;
    topology.num_vertices = nx*ny*nz;
    topology.neighbours.resize(topology.num_vertices);

    auto get_vertex = [ny, nz](int x, int y, int z){
        return x*ny*nz + y*nz + z;
    };

    for(int x{0}; x < nx; ++x){
        for(int y{0}; y < ny; ++y){
            for(int z{0}; z < nz;++z){
                int vertex = get_vertex(x,y,z);

                std::array<int, 3> left    = {(x-1 + nx)%nx, y, z};
                std::array<int, 3> right   = {(x+1)%nx, y, z};
                std::array<int, 3> top     = {x, (y-1+ny)%ny, z};
                std::array<int, 3> bottom  = {x, (y+1)%ny, z};
                std::array<int, 3> front   = {x, y, (z-1+nz)%nz};
                std::array<int, 3> back    = {x, y, (z+1)%nz};

                int left_vertex = get_vertex(left[0], left[1], left[2]);
                int right_vertex = get_vertex(right[0], right[1], right[2]);
                int top_vertex = get_vertex(top[0], top[1], top[2]);
                int bottom_vertex = get_vertex(bottom[0], bottom[1], bottom[2]);
                int front_vertex = get_vertex(front[0], front[1], front[2]);
                int back_vertex = get_vertex(back[0], back[1], back[2]);

                topology.neighbours[vertex] = {
                    left_vertex, right_vertex, 
                    top_vertex, bottom_vertex, 
                    front_vertex, back_vertex   
                };
            }
        }
    }
    return topology;
}

// =========================== TOPOLOGY 3: Hypercube ===========================
Topology create_hypercube(int num_dims){
    if((num_dims < 1) || (num_dims) > 6){
        throw std::invalid_argument("Number of dimensions must be between 1 and 6.");
    }

    int num_vertices = 1<<num_dims;

    Topology topology;
    topology.num_vertices = num_vertices;
    topology.neighbours.resize(topology.num_vertices);

    for(int vertex{0}; vertex < num_vertices; ++vertex){
        topology.neighbours[vertex].reserve(num_dims);

        for(int k{0}; k < num_dims; ++k){
            int neighbour = vertex ^ (1 << k);
            topology.neighbours[vertex].push_back(neighbour);
        }
    }
    return topology;
}


// ==============================================================================
// ============================= OTHER FUNCTIONS ================================
// ==============================================================================


// ========================== ADJACENCY/DIST Matrix ============================
std::vector<std::vector<int>> adjacency_matrix(const Topology& topology){

    int num_vertices = topology.num_vertices;
    std::vector<std::vector<int>> adj_matrix(num_vertices, std::vector<int>(num_vertices, 0));

    for(int vertex{0}; vertex < num_vertices; ++vertex){
        for(auto nbr: topology.neighbours[vertex]){
            adj_matrix[vertex][nbr] = 1;
        }
    }
    return adj_matrix;
}

std::vector<std::vector<int>> distance_matrix_torus_2d(int nx, int ny){
    if((nx<3) || (ny<3)){
        throw std::invalid_argument("Minimum dimensions should be 3.");
    }

    int num_vertices = nx*ny;
    std::vector<std::vector<int>> distance_matrix(num_vertices, std::vector<int>(num_vertices, 0));

    auto get_vertex_coord = [ny](int vertex_id){
        int x = vertex_id/ny;
        int y = vertex_id%ny;
        return std::array<int, 2>{x,y};
    };

    for(int i{0}; i<num_vertices; ++i){
        auto [xi, yi] = get_vertex_coord(i);

        for(int j{0}; j<num_vertices; ++j){
            auto [xj, yj] = get_vertex_coord(j);

            int dx = std::abs(xi - xj);
            int dy = std::abs(yi - yj);

            dx = std::min(dx, nx - dx);
            dy = std::min(dy, ny - dy);

            distance_matrix[i][j] = dx+dy;
        }
    }
    return distance_matrix;
}

std::vector<std::vector<int>> distance_matrix_torus_3d(int nx, int ny, int nz){
    if((nx<3) || (ny<3) || (nz<3)){
        throw std::invalid_argument("Minimum dimensions should be 3.");
    }

    int num_vertices = nx*ny*nz;
    std::vector<std::vector<int>> distance_matrix(num_vertices, std::vector<int>(num_vertices, 0));

    auto get_vertex_coord = [ny, nz](int vertex_id){
        int x = vertex_id / (ny * nz);
        int y = (vertex_id / nz) % ny;
        int z = vertex_id % nz;
        return std::array<int, 3>{x,y,z};
    };

    for(int i{0}; i<num_vertices; ++i){
        auto [xi, yi, zi] = get_vertex_coord(i);

        for(int j{0}; j<num_vertices; ++j){
            auto [xj, yj, zj] = get_vertex_coord(j);

            int dx = std::abs(xi - xj);
            int dy = std::abs(yi - yj);
            int dz = std::abs(zi - zj);

            dx = std::min(dx, nx - dx);
            dy = std::min(dy, ny - dy);
            dz = std::min(dz, nz - dz);

            distance_matrix[i][j] = dx+dy+dz;
        }
    }
    return distance_matrix;
}

std::vector<std::vector<int>> distance_matrix_hypercube(int num_dims){
    if((num_dims < 1) || (num_dims) > 6){
        throw std::invalid_argument("Number of dimensions must be between 1 and 6.");
    }

    int num_vertices = 1<<num_dims;
    std::vector<std::vector<int>> distance_matrix(num_vertices, std::vector<int>(num_vertices, 0));

    for(int i{0}; i<num_vertices; ++i){
        for(int j{0}; j<num_vertices; ++j){
            distance_matrix[i][j] = std::popcount(static_cast<unsigned int>(i ^ j));
        }
    }
    return distance_matrix;
}

std::vector<std::vector<int>> distance_matrix_bfs(const Topology& topology){

    int num_vertices = topology.num_vertices;
    std::vector<std::vector<int>> distance_matrix(num_vertices, std::vector<int>(num_vertices, -1));

    for(int vertex{0}; vertex<num_vertices; ++vertex){

        std::queue<int> queue;
        distance_matrix[vertex][vertex] = 0;
        queue.push(vertex);

        while(!queue.empty()){

            int u=queue.front();
            queue.pop();

            for(auto v: topology.neighbours[u]){
                if(distance_matrix[vertex][v]==-1){
                    distance_matrix[vertex][v] = distance_matrix[vertex][u] + 1;
                    queue.push(v);
                }
            }
        }
    }
    return distance_matrix;
}


// ============================ Graph Properties ==============================
GraphProperties compute_graph_properties(const std::vector<std::vector<int>>& distance_matrix, const Topology& topology){

    int num_vertices = topology.num_vertices;

    if(num_vertices <= 1){
        throw std::invalid_argument("Insufficient vertices.");
    }

    if(topology.neighbours.size() != static_cast<size_t>(num_vertices)){
        throw std::invalid_argument("Invalid neighbour list size.");
    }

    if(distance_matrix.size() != static_cast<size_t>(num_vertices)){
        throw std::invalid_argument("Invalid distance matrix size.");
    }

    for(const auto& row: distance_matrix){
        if(row.size() != static_cast<size_t>(num_vertices)){
            throw std::invalid_argument("Invalid distance matrix dimensions.");
        }
    }

    // 1. degree:
   for(const auto& nbr: topology.neighbours){
        if(nbr.size() != topology.neighbours[0].size()){
            throw std::invalid_argument("Unequal neighbour size.");
        }
    }
    int degree = static_cast<int>(topology.neighbours[0].size());

    // 2. diameter:
    int diameter{0};
    long long total_distance{0};
    for(size_t i{0}; i < distance_matrix.size(); ++i){
        for(size_t j{0}; j < distance_matrix.size(); ++j){

            if(distance_matrix[i][j] < 0){
                throw std::invalid_argument("Invalid shortest-path distance.");
            }

            diameter = std::max(diameter, distance_matrix[i][j]);
            total_distance += distance_matrix[i][j];
        }
    }

    // 3. avg shortest distance:
    double average_distance = static_cast<double>(total_distance)  / (static_cast<double>(num_vertices) * (num_vertices - 1));

    return GraphProperties{degree, diameter, average_distance};
}


// =============================== GRAY CODE =================================
int torus_to_hypercube(int vertex_id){
    if((vertex_id < 0) || (vertex_id > 63)){
        throw std::invalid_argument("Vertex id should be between 0 and 63.");
    }

    int x = vertex_id / 16;
    int y = (vertex_id / 4) % 4;
    int z = vertex_id % 4;

    auto gray_code = [](int coord){
        return coord ^ (coord >> 1);
    };

    int gray_x = gray_code(x);
    int gray_y = gray_code(y);
    int gray_z = gray_code(z);

    return (gray_x << 4) | (gray_y << 2) | gray_z;
}

int hypercube_to_torus(int vertex_id){

    if((vertex_id < 0) || (vertex_id > 63)){
        throw std::invalid_argument("Vertex id should be between 0 and 63.");
    }

    int gray_x = (vertex_id >> 4) & 3;
    int gray_y = (vertex_id >> 2) & 3;
    int gray_z = vertex_id & 3;

    auto inverse_gray_code = [](int gray){
        return gray ^ (gray >> 1);
    };

    int x = inverse_gray_code(gray_x);
    int y = inverse_gray_code(gray_y);
    int z = inverse_gray_code(gray_z);

    return x * 16 + y * 4 + z;
}