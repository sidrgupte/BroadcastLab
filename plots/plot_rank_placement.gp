load "plots/theme.gp"

set output sprintf("figures/rank_placement%s", extension)
set datafile separator comma

set style data histograms
set style histogram clustered gap 1
set style fill solid 0.9 noborder
set boxwidth 0.9

set yrange [0:3500]
set ytics 500

set ylabel "Execution time (ms)" textcolor rgb text_color
set xlabel "Physical rank placement" textcolor rgb text_color

set xtics rotate by -30 font ",9"
set key top left font ",9"

topologies = "torus_2d torus_3d hypercube"

set multiplot layout 1,3 \
    title "Rank Placement: 64 Ranks, N = 10^{8}, 512 KiB Chunks" \
    font ",14" textcolor rgb text_color

do for [i=1:3] {

    topology = word(topologies,i)
    filename = sprintf( \
        "results/plot_data/placement_%s.csv", topology)

    set title (i == 1 ? "2D Torus" : \
              i == 2 ? "3D Torus" : "Hypercube") \
              textcolor rgb text_color

    if (i > 1) {
        unset ylabel
    }

    set xtics ("1N" 0, \
               "2N Contig." 1, \
               "2N Interl." 2, \
               "4N Contig." 3, \
               "4N Interl." 4)

    plot filename every ::1 using 2 \
             lc rgb "#d88a29" title "MPI\\_Bcast", \
         filename every ::1 using 3 \
             lc rgb "#3478c9" title "Unchunked", \
         filename every ::1 using 4 \
             lc rgb "#229b79" title "Pipelined"
}

unset multiplot
set output