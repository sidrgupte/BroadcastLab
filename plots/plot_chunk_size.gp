load "plots/theme.gp"

set output sprintf("figures/chunk_size%s", extension)
set datafile separator comma

set logscale x 2
set logscale y

set xrange [20:12000]
set yrange [3:2500]

set xtics ("32" 32, "128" 128, "512" 512, \
           "2048" 2048, "8192" 8192)

set ytics (5, 10, 50, 100, 500, 1000, 2000)

set xlabel "Chunk size (KiB)" textcolor rgb text_color
set ylabel "Execution time (ms)" textcolor rgb text_color

set key bottom right font ",9"

set style line 1 lc rgb "#229b79" lw 2 pt 7 ps 0.7
set style line 2 lc rgb "#229b79" lw 2 pt 5 ps 0.7 dt 2
set style line 3 lc rgb "#229b79" lw 2 pt 9 ps 0.7 dt 3

topologies = "torus_2d torus_3d hypercube"

array counts[3] = [1000000, 10000000, 100000000]
array labels[3] = ["N = 10^{6}", "N = 10^{7}", "N = 10^{8}"]

set multiplot layout 1,3 \
    title "Chunk-Size Sensitivity: 64 Ranks, Single Node" \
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
        sprintf("results/plot_data/chunk_%s_%d.csv", \
                topology, counts[j]) \
        every ::1 using 1:2:3:4 \
        with yerrorbars ls j notitle, \
        for [j=1:3] \
        sprintf("results/plot_data/chunk_%s_%d.csv", \
                topology, counts[j]) \
        every ::1 using 1:2 \
        with linespoints ls j title labels[j]
}

unset multiplot
set output