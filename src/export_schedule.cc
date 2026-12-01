#include "schedule.hh"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

void export_schedule(const BroadcastSchedule& schedule,
                     const std::string& topology)
{
    const std::string path =
        "results/topology/schedule_" + topology + ".csv";

    std::ofstream file(path);

    if (!file)
        throw std::runtime_error("Cannot open " + path);

    file << "parent,child,receive_round\n";

    for (int child{1};
         child < static_cast<int>(schedule.parent.size());
         ++child)
    {
        file << schedule.parent[child] << ","
             << child << ","
             << schedule.receive_round[child] << "\n";
    }

    std::cout << "Exported: " << path << "\n";
}

int main()
{
    std::filesystem::create_directories("results/topology");

    export_schedule(build_torus_2d_schedule(8, 8),
                    "torus_2d");

    export_schedule(build_torus_3d_schedule(4, 4, 4),
                    "torus_3d");

    export_schedule(build_hypercube_schedule(6),
                    "hypercube");

    return 0;
}