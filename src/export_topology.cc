#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>
#include <string>
#include <stdexcept>
#include <iomanip>

#include <topology.hh>

void save_matrix(const std::vector<std::vector<int>>& matrix, const std::string& filename){
    std::ofstream file(filename);
    if(!file.is_open()){
        throw std::runtime_error("Unable to open file: " + filename);
    }

    for(size_t i{0}; i<matrix.size(); ++i){
        for(size_t j{0}; j<matrix[i].size(); ++j){
            if(j > 0){
                file << ",";
            }
            file << matrix[i][j];
        }
        file << "\n";
    }
    file.close();

    if(!file){
        throw std::runtime_error("Unable to write file: " + filename);
    }
}

void save_graph_properties(const std::string& filename){

    Topology torus2d = create_torus_2d(8, 8);
    Topology torus3d = create_torus_3d(4, 4, 4);
    Topology hypercube = create_hypercube(6);

    auto dist2d = distance_matrix_torus_2d(8, 8);
    auto dist3d = distance_matrix_torus_3d(4, 4, 4);
    auto dist_hc = distance_matrix_hypercube(6);

    GraphProperties gp_2d = compute_graph_properties(dist2d, torus2d);
    GraphProperties gp_3d = compute_graph_properties(dist3d, torus3d);
    GraphProperties gp_hc = compute_graph_properties(dist_hc, hypercube);

    
    std::ofstream file(filename);
    if(!file.is_open()){
        throw std::runtime_error("Unable to open file: " + filename);
    }

    file << std::fixed << std::setprecision(12);
    file << "topology,num_vertices,degree,diameter,average_distance\n";

    // 2d Torus:
    file << "torus_2d" << "," 
         << torus2d.num_vertices << ","
         << gp_2d.degree << ","
         << gp_2d.diameter << ","
         << gp_2d.average_distance << "\n";

    
    // 3d Torus:
    file << "torus_3d" << "," 
         << torus3d.num_vertices << ","
         << gp_3d.degree << ","
         << gp_3d.diameter << ","
         << gp_3d.average_distance << "\n";

    // Hypercube:
    file << "hypercube" << "," 
         << hypercube.num_vertices << ","
         << gp_hc.degree << ","
         << gp_hc.diameter << ","
         << gp_hc.average_distance << "\n";

    file.close();

    if(!file){
        throw std::runtime_error("Unable to write file: " + filename);
    }
}

int main(){

    const std::string output_dir = "results/topology/";
    std::filesystem::create_directories(output_dir);

    // Topology 1: 2D Torus
    Topology torus2d = create_torus_2d(8, 8);
    auto adjacency_matrix_2d = adjacency_matrix(torus2d);
    auto dist_2d = distance_matrix_torus_2d(8, 8);
    save_matrix(adjacency_matrix_2d, output_dir + "adjacency_torus_2d.csv");
    save_matrix(dist_2d, output_dir + "distance_torus_2d.csv");

    // Topology 2: 3D Torus
    Topology torus3d = create_torus_3d(4, 4, 4);
    auto adjacency_matrix_3d = adjacency_matrix(torus3d);
    auto dist_3d = distance_matrix_torus_3d(4, 4, 4);
    save_matrix(adjacency_matrix_3d, output_dir + "adjacency_torus_3d.csv");
    save_matrix(dist_3d, output_dir + "distance_torus_3d.csv");

    // Topology 3: Hypercube
    Topology hypercube = create_hypercube(6);
    auto adjacency_matrix_hc = adjacency_matrix(hypercube);
    auto dist_hc = distance_matrix_hypercube(6);
    save_matrix(adjacency_matrix_hc, output_dir + "adjacency_hypercube.csv");
    save_matrix(dist_hc, output_dir + "distance_hypercube.csv");
    
    // graph properties:
    save_graph_properties(output_dir + "graph_properties.csv");

    return 0;
}