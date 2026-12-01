#pragma once

#include <mpi.h>
#include "topology.hh"

MPI_Comm create_graph_comm(const Topology& topology, MPI_Comm base_comm);