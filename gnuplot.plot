set xlabel "Day of June 2003"
set ylabel "Number of Paths"
set xrange [2:31]
set yrange [0:80000]
#set yrange [0:300000]
#set yrange [0:200]
#set terminal postscript landscape
#set output 'out.ps'
#plot 'gnuplot.dat' using 1:2 with lines, 'gnuplot.dat' using 1:3 with lines
plot 'gnuplot.dat' using 1:2, 'gnuplot.dat' using 1:3
