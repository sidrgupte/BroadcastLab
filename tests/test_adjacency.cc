#include <iostream>
#include <mpi.h>

#include "topology.hh"

bool test_adjacency(const Topology& topology, int expected_degree) {

    std::vector<std::vector<int>> matrix = adjacency_matrix(topology);

    int num_rows = matrix.size();

    if (num_rows == 0) {
        std::cerr << "Adjacency matrix is empty.\n";
        return false;
    }

    int num_cols = matrix[0].size();

    // 1. Check whether the matrix is square
    if (num_rows != num_cols) {
        std::cerr << "Adjacency matrix is not square.\n";
        return false;
    }

    // 2. Check whether all rows have equal length
    for (int i = 0; i < num_rows; ++i) {
        if(matrix[i].size() != static_cast<size_t>(num_cols)) {
            std::cerr << "Matrix has unequal number of columns.\n";
            return false;
        }
    }

    std::vector<int> sum_rows(num_rows, 0);
    std::vector<int> sum_cols(num_cols, 0);

    int total_sum{0};

    for (int i = 0; i < num_rows; ++i) {
        for (int j = 0; j < num_cols; ++j) {

            // 3. Check for binary entries
            if (matrix[i][j] != 0 && matrix[i][j] != 1) {
                std::cerr << "Matrix contains non-binary entries.\n";
                return false;
            }

            // 4. Check for zero diagonal
            if (i == j && matrix[i][j] != 0) {
                std::cerr << "Non-zero diagonal at vertex "
                          << i << ".\n";
                return false;
            }

            // 5. Check symmetry
            if (matrix[i][j] != matrix[j][i]) {
                std::cerr << "Matrix is not symmetric at ("
                          << i << ", " << j << ").\n";
                return false;
            }

            // Accumulate sums
            sum_rows[i] += matrix[i][j];
            sum_cols[j] += matrix[i][j];
            total_sum += matrix[i][j];
        }
    }

    // 6. Check row sums
    for (int i = 0; i < num_rows; ++i) {
        if (sum_rows[i] != expected_degree) {
            std::cerr << "Incorrect row sum at row " << i
                      << ". Expected: " << expected_degree
                      << ", Actual: " << sum_rows[i] << "\n";
            return false;
        }
    }

    // 7. Check column sums
    for (int j = 0; j < num_cols; ++j) {
        if (sum_cols[j] != expected_degree) {
            std::cerr << "Incorrect column sum at column " << j
                      << ". Expected: " << expected_degree
                      << ", Actual: " << sum_cols[j] << "\n";
            return false;
        }
    }

    // 8. Check sum of all entries
    int expected_sum = num_rows * expected_degree;

    if (total_sum != expected_sum) {
        std::cerr << "Incorrect total sum."
                  << " Expected: " << expected_sum
                  << ", Actual: " << total_sum << "\n";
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
        std::cout << "Test Result: " << test_adjacency(torus2d, 4) << "\n";
    }

    {
        std::cout << "===== Testing (4x4x4) 3D Torus =====\n";
        Topology torus3d = create_torus_3d(4, 4, 4);
        std::cout << "Test Result: " << test_adjacency(torus3d, 6) << "\n";
    }

    {
        std::cout << "===== Testing (6 dim) Hypercube =====\n";
        Topology hypercube = create_hypercube(6);
        std::cout << "Test Result: " << test_adjacency(hypercube, 6) << "\n";
    }

    



    MPI_Finalize();
}