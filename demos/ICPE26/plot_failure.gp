max1=1.0
max2=1.0
max3=1.0
if (ARGC >= 1) max1=ARG1
if (ARGC >= 2) max2=ARG2
if (ARGC >= 3) max3=ARG3
plot   "Res/fail_cdf.txt"          u 1:($3 * max1) w steps lw 3 title "No resend"
replot "Res/fail_resend_cdf.txt"   u 1:($3 * max2) w steps lw 3 title "Resend after timeout"
replot "Res/fail_critical_cdf.txt" u 1:($3 * max3) w steps lw 3 title "Always resend"

set term postscript eps color
set output "Res/fail.eps"
replot
