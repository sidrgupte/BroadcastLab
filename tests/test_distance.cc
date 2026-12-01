#include <iostream>
#include <mpi.h>

#include "topology.hh"

bool test_distance(const std::vector<std::vector<int>>& dist_math, const std::vector<std::vector<int>>& dist_bfs){

    if(dist_math.empty() || dist_bfs.empty()){
        return false;
    }

    // 1. identical dims: rows:
    if(dist_math.size() != dist_bfs.size()) return false;

    // 2. check square:
    auto is_square = [](const std::vector<std::vector<int>>& matrix){
        for(const auto& row: matrix){
            if(row.size() != matrix.size()){
                return false;
            }
        }
        return true;
    };
    if((!is_square(dist_math)) || (!is_square(dist_bfs))){
        std::cerr << "Distance matrix is not square.\n";
        return false;
    }

    // 3. corresponding entries:
    for(size_t row{0}; row < dist_math.size(); ++row){
        for(size_t col{0}; col < dist_math.size(); ++col){
            if(dist_math[row][col] != dist_bfs[row][col]){
                std::cerr << "Matrices have unequal entry at [" << row << "][" << col << "].\n";
                return false;
            }
        }
    }

    // 4. diagonals are zero:
    auto are_diagonals_zero = [](const std::vector<std::vector<int>>& matrix){
        for(size_t i{0}; i<matrix.size(); ++i){
            if(matrix[i][i]!=0){
                std::cerr << "Diagonal element at [" << i << "][" << i << "]. is non zero.\n";
                return false;
            }
        }
        return true;
    };
    if((!are_diagonals_zero(dist_math)) || (!are_diagonals_zero(dist_bfs))){
        std::cerr << "Non-zero diagonal entry/entries.\n";
        return false;
    }
    
    // 5. symmetric:
    auto is_symmetric = [](const std::vector<std::vector<int>>& matrix){
        for(size_t i{0}; i<matrix.size(); ++i){
            for(size_t j{0}; j<matrix.size(); ++j){
                if(matrix[i][j] != matrix[j][i]){
                    std::cerr << "Matrix is not symmetric.\n";
                    return false;
                }
            }
        }
        return true;
    };
    if((!is_symmetric(dist_math)) || (!is_symmetric(dist_bfs))){
        return false;
    }

    // 6. negative entries:
    auto is_non_negative = [](const std::vector<std::vector<int>>& matrix){
        for(size_t i{0}; i<matrix.size(); ++i){
            for(size_t j{0}; j<matrix.size(); ++j){
                if(matrix[i][j] < 0){
                    std::cerr << "Matrix has negative entries.\n";
                    return false;
                }
            }
        }
        return true;
    };
    if((!is_non_negative(dist_math)) || (!is_non_negative(dist_bfs))){
        return false;
    }
    return true;
}


int main(int argc, char**argv){
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    std::cout << "Rank " << rank << "/" << size << "\n";

    {
        std::cout << "===== Testing (8x8) 2D Torus =====\n";
        Topology torus2d = create_torus_2d(8, 8);
        auto dist_math = distance_matrix_torus_2d(8, 8);
        auto dist_bfs = distance_matrix_bfs(torus2d);
        std::cout << "Pass: " << test_distance(dist_math, dist_bfs) << "\n";
    }

    {
        std::cout << "===== Testing (4x4x4) 3D Torus =====\n";
        Topology torus3d = create_torus_3d(4, 4, 4);
        auto dist_math = distance_matrix_torus_3d(4, 4, 4);
        auto dist_bfs = distance_matrix_bfs(torus3d);
        std::cout << "Pass: " << test_distance(dist_math, dist_bfs) << "\n";
    }

    {
        std::cout << "===== Testing (6 dim) Hypercube =====\n";
        Topology hypercube = create_hypercube(6);
        auto dist_math = distance_matrix_hypercube(6);
        auto dist_bfs = distance_matrix_bfs(hypercube);
        std::cout << "Pass: " << test_distance(dist_math, dist_bfs) << "\n";
    }

    MPI_Finalize();
}