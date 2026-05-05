max1=1.0
max2=1.0
max3=1.0
if (ARGC >= 1) max1=ARG1
if (ARGC >= 2) max2=ARG2
if (ARGC >= 3) max3=ARG3
plot   "Res/base_cdf.txt"      u 1:($3 * max1) w steps lw 3 title "Base"
replot "Res/finetuned_cdf.txt" u 1:($3 * max2) w steps lw 3 title "Fine Tuned"
replot "Res/over_cdf.txt"      u 1:($3 * max3) w steps lw 3 title "Overallocated"

set term postscript eps color
set output "Res/base.eps"
replot
