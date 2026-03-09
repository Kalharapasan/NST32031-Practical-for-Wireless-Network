# Set terminal type as Portable Document Format
set terminal pdf

# Set the output file name
set output 'SmartphoneAnalysis.pdf'

# Set the graph titles
set title "Smartphone Attributes"

# Use multiplot to create two plots
set multiplot layout 2,1

# Plot 1: Battery Capacity vs Price (lines)
set title "Battery Capacity vs Price"
set xlabel "Price (USD)"
set ylabel "Battery Capacity (mAh)"
set grid
plot 'SmartphoneData.txt' using 4:2 with lines title "Battery Capacity vs Price" lw 2

# Plot 2: Screen Size vs Price (lines with points)
set title "Screen Size vs Price"
set xlabel "Price (USD)"
set ylabel "Screen Size (inches)"
set grid
plot 'SmartphoneData.txt' using 4:3 with linespoints title "Screen Size vs Price" lw 2 pt 7 ps 1

# End multiplot
unset multiplot
