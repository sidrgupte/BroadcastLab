if (!exists("theme")) {
    theme = "light"
}

if (theme eq "dark") {
    set terminal svg enhanced dynamic \
        font "Liberation Serif,16" size 1200,420

    text_color = "#e2e8f0"
    grid_color = "#334155"

    extension = "_dark.svg"
} else {
    set terminal pdfcairo enhanced color transparent \
        font "Liberation Serif,11" size 10in,3.5in

    text_color = "#222222"
    grid_color = "#dddddd"

    extension = ".pdf"
}

set border lw 0.8 lc rgb text_color
set tics out nomirror textcolor rgb text_color

set key textcolor rgb text_color
set grid ytics lc rgb grid_color

set style line 1 lc rgb "#d88a29" lw 2 pt 5 ps 0.7
set style line 2 lc rgb "#3478c9" lw 2 pt 7 ps 0.7
set style line 3 lc rgb "#229b79" lw 2 pt 9 ps 0.7