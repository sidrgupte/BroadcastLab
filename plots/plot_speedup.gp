load "plots/theme.gp"

set output sprintf("figures/speedup%s", extension)
set datafile separator comma

set logscale x
set xrange [7e5:1.5e8]
set yrange [0:1.3]

set xtics ("10^{6}" 1e6, "10^{7}" 1e7, "10^{8}" 1e8)
set ytics 0.2

set xlabel "Number of doubles" textcolor rgb text_color
set ylabel "Speedup relative to MPI\\_Bcast" textcolor rgb text_color

set key bottom right font ",9"

set style line 1 lc rgb "#d88a29" lw 2 dt 2

topologies = "torus_2d torus_3d hypercube"

set multiplot layout 1,3 \
    title "Broadcast Speedup: 64 Ranks, Single Node, 512 KiB Chunks" \
    font ",14" textcolor rgb text_color

do for [i=1:3] {

    topology = word(topologies,i)
    filename = sprintf("results/plot_data/speedup_%s.csv", topology)

    set title (i == 1 ? "2D Torus" : \
              i == 2 ? "3D Torus" : "Hypercube") \
              textcolor rgb text_color

    if (i > 1) {
        unset ylabel
    }

    plot 1 with lines ls 1 title "MPI\\_Bcast", \
         filename every ::1 using 1:2 \
             with linespoints ls 2 title "Unchunked", \
         filename every ::1 using 1:3 \
             with linespoints ls 3 title "Pipelined"
}

unset multiplot
set output