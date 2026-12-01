load "plots/theme.gp"

set output sprintf("figures/pipeline_heatmap%s", extension)
set datafile separator comma

unset grid
unset key

set xrange [-0.5:4.5]
set yrange [-0.5:2.5]

set xtics ("32" 0, "128" 1, "512" 2, \
           "2048" 3, "8192" 4)

set ytics ("10^{6}" 0, "10^{7}" 1, "10^{8}" 2)

set xlabel "Chunk size (KiB)" textcolor rgb text_color
set ylabel "Number of doubles" textcolor rgb text_color

set cbrange [0.4:1.6]
set cbtics 0.2 textcolor rgb text_color

set palette defined ( \
    0.4 "#d6604d", \
    1.0 "#ffffff", \
    1.6 "#229b79")

topologies = "torus_2d torus_3d hypercube"

set multiplot layout 1,3 \
    title "Pipeline Speedup: 64 Ranks, Single Node" \
    font ",14" textcolor rgb text_color

do for [i=1:3] {

    topology = word(topologies,i)
    filename = sprintf( \
        "results/plot_data/heatmap_%s.csv", topology)

    set title (i == 1 ? "2D Torus" : \
              i == 2 ? "3D Torus" : "Hypercube") \
              textcolor rgb text_color

    if (i > 1) {
        unset ylabel
    }

    plot filename matrix with image, \
         filename matrix using 1:2:(sprintf("%.2f",$3)) \
             with labels tc rgb "#222222" font ",10"
}

unset multiplot
set output