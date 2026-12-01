#pragma once

#include <mpi.h>
#include "schedule.hh"

void my_bcast(double* buffer, int count, const BroadcastSchedule& schedule, MPI_Comm graph_comm);
void my_bcast_pipelined(double* buffer, int count, const BroadcastSchedule& schedule, MPI_Comm graph_comm, int chunk_size);
