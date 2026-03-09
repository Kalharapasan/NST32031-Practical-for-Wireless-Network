set terminal pdf
set output 'SmartphoneAnalysis.pdf'
set title "Smartphone Attributes"
plot 'SmartphoneData.txt' using 2:4 with lines title 'Battery Capacity vs Price'
plot 'SmartphoneData.txt' using 3:4 with linespoints title 'Screen Size vs Price'
