load "plots/theme.gp"

set output sprintf("figures/inter_node_traffic%s", extension)
set datafile separator comma

set style data histograms
set style histogram clustered gap 1
set style fill solid 0.9 noborder
set boxwidth 0.9

set yrange [0:70]
set ytics 10

set ylabel "Inter-node transmissions" textcolor rgb text_color
set xlabel "Physical rank placement" textcolor rgb text_color

set xtics ("Single node" 0, \
           "2N Contiguous" 1, \
           "2N Interleaved" 2, \
           "4N Contiguous" 3, \
           "4N Interleaved" 4)

set key at graph 0.04, graph 0.85 left top

set title "Inter-node Broadcast Transmissions: 64 Ranks" \
    textcolor rgb text_color font ",14"

set arrow 1 from graph 0, first 63 to graph 1, first 63 \
    nohead dt 2 lw 1.5 lc rgb text_color

set label 1 "Total tree edges = 63" \
    at graph 0.98, first 65 right \
    textcolor rgb text_color font ",10"

filename = "results/plot_data/inter_node_traffic.csv"

plot filename every ::1 using 2 \
         lc rgb "#8b5cf6" title "2D Torus", \
     filename every ::1 using 3 \
         lc rgb "#0891b2" title "3D Torus", \
     filename every ::1 using 4 \
         lc rgb "#db7093" title "Hypercube"

set output