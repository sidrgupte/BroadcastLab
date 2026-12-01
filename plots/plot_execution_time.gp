load "plots/theme.gp"

set output sprintf("figures/execution_time%s", extension)
set datafile separator comma

set logscale xy
set xrange [7e5:1.5e8]
set yrange [3:2000]

set xtics ("10^{6}" 1e6, "10^{7}" 1e7, "10^{8}" 1e8)
set ytics (5, 10, 50, 100, 500, 1000)

set xlabel "Number of doubles" textcolor rgb text_color
set ylabel "Execution time (ms)" textcolor rgb text_color

set key top left font ",9"

topologies = "torus_2d torus_3d hypercube"
methods = "mpi unchunked pipelined"

array labels[3] = ["MPI\\_Bcast", "Unchunked", "Pipelined"]

set multiplot layout 1,3 \
    title "Broadcast Execution Time: 64 Ranks, Single Node, 512 KiB Chunks" \
    font ",14" textcolor rgb text_color

do for [i=1:3] {

    topology = word(topologies,i)

    set title (i == 1 ? "2D Torus" : \
              i == 2 ? "3D Torus" : "Hypercube") \
              textcolor rgb text_color

    if (i > 1) {
        unset ylabel
    }

    plot for [j=1:3] \
        sprintf("results/plot_data/execution_%s_%s.csv", \
                topology, word(methods,j)) \
        every ::1 using 1:2:3:4 \
        with yerrorbars ls j notitle, \
        for [j=1:3] \
        sprintf("results/plot_data/execution_%s_%s.csv", \
                topology, word(methods,j)) \
        every ::1 using 1:2 \
        with linespoints ls j title labels[j]
}

unset multiplot
set output