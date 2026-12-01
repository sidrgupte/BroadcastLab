load "plots/theme.gp"

set output sprintf("figures/topology_comparison%s", extension)
set datafile separator comma

set logscale x 2
set xrange [20:12000]
set yrange [0.4:1.8]

set xtics ("32" 32, "128" 128, "512" 512, \
           "2048" 2048, "8192" 8192)

set ytics 0.2

set xlabel "Chunk size (KiB)" textcolor rgb text_color
set ylabel "Hypercube / 3D Torus" textcolor rgb text_color

set key bottom right font ",9"

set style line 4 lc rgb text_color lw 1.5 dt 2

array counts[3] = [1000000, 10000000, 100000000]
array titles[3] = ["N = 10^{6}", "N = 10^{7}", "N = 10^{8}"]

set multiplot layout 1,3 \
    title "Isomorphic Network Comparison: 64 Ranks, Single Node" \
    font ",14" textcolor rgb text_color

do for [i=1:3] {

    filename = sprintf( \
        "results/plot_data/isomorphism_%d.csv", counts[i])

    set title titles[i] textcolor rgb text_color

    if (i > 1) {
        unset ylabel
    }

    plot 1 with lines ls 4 title "Equal performance", \
         filename every ::1 using 1:2 \
             with linespoints ls 1 title "MPI\\_Bcast", \
         filename every ::1 using 1:3 \
             with linespoints ls 2 title "Unchunked", \
         filename every ::1 using 1:4 \
             with linespoints ls 3 title "Pipelined"
}

unset multiplot
set output