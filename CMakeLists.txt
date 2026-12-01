cmake_minimum_required(VERSION 3.20)

project(BroadcastLab VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(MPI REQUIRED COMPONENTS CXX)

add_executable(main src/main.cc)
target_link_libraries(main PRIVATE broadcast_core)
target_compile_options(main PRIVATE -Wall -Wextra -Wpedantic)

# tests:
add_executable(test_torus2d tests/test_torus2d.cc)
target_link_libraries(test_torus2d PRIVATE broadcast_core)
target_compile_options(test_torus2d PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_torus3d tests/test_torus3d.cc)
target_link_libraries(test_torus3d PRIVATE broadcast_core)
target_compile_options(test_torus3d PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_hypercube tests/test_hypercube.cc)
target_link_libraries(test_hypercube PRIVATE broadcast_core)
target_compile_options(test_hypercube PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_adjacency tests/test_adjacency.cc)
target_link_libraries(test_adjacency PRIVATE broadcast_core)
target_compile_options(test_adjacency PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_distance tests/test_distance.cc)
target_link_libraries(test_distance PRIVATE broadcast_core)
target_compile_options(test_distance PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_graph_properties tests/test_graph_properties.cc)
target_link_libraries(test_graph_properties PRIVATE broadcast_core)
target_compile_options(test_graph_properties PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_isomorphism tests/test_isomorphism.cc)
target_link_libraries(test_isomorphism PRIVATE broadcast_core)
target_compile_options(test_isomorphism PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_mpi_utils tests/test_mpi_utils.cc)
target_link_libraries(test_mpi_utils PRIVATE broadcast_core)
target_compile_options(test_mpi_utils PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_schedule tests/test_schedule.cc)
target_link_libraries(test_schedule PRIVATE broadcast_core)
target_compile_options(test_schedule PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_broadcast tests/test_broadcast.cc)
target_link_libraries(test_broadcast PRIVATE broadcast_core)
target_compile_options(test_broadcast PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_broadcast_pipelined tests/test_broadcast_pipelined.cc)
target_link_libraries(test_broadcast_pipelined PRIVATE broadcast_core)
target_compile_options(test_broadcast_pipelined PRIVATE -Wall -Wextra -Wpedantic)

add_executable(export_topology src/export_topology.cc)
target_link_libraries(export_topology PRIVATE broadcast_core)
target_compile_options(export_topology PRIVATE -Wall -Wextra -Wpedantic)

add_executable(export_schedule src/export_schedule.cc)
target_link_libraries(export_schedule PRIVATE broadcast_core)
target_compile_options(export_schedule PRIVATE -Wall -Wextra -Wpedantic)

add_executable(benchmark_broadcast benchmarks/benchmark_broadcast.cc)
target_link_libraries(benchmark_broadcast PRIVATE broadcast_core)
target_compile_options(benchmark_broadcast PRIVATE -Wall -Wextra -Wpedantic)

# libs:
add_library(broadcast_core STATIC
    src/topology.cc
    src/schedule.cc
    src/broadcast.cc
    src/mpi_utils.cc
)
target_link_libraries(broadcast_core PUBLIC MPI::MPI_CXX)
target_include_directories(broadcast_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(broadcast_core PRIVATE -Wall -Wextra -Wpedantic)
