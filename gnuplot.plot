set xlabel "Day of June 2003"
set ylabel "Number of Paths"
#set xrange [8:20]
#set yrange [0:70000]
set yrange [0:30000]
#set terminal postscript landscape
#set output 'out.ps'
plot 'gnuplot.dat' using 1:2 with lines, 'gnuplot.dat' using 1:3 with lines
