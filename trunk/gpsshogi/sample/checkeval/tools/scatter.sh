#!/bin/sh -
input=$1;
kind=$2
xmethod=$3
ymethod=$4

# usage
# ../tools/scatter.sh validation-proof+null-null+pd-null.scat proven null+null ev+null

base=`basename $input .scat`
output="$base.eps"
every="";
if [ $kind = "disproven" ]; then
  every="every 2";
fi

title="$kind positions"
xlabel="total nodes ($xmethod)"
ylabel="total nodes ($ymethod)"
gnuplot <<EOF
set term postscript eps 22
set out '$output'
set logscale xy
set xlabel '$xlabel'
set ylabel '$ylabel'
plot '$input' $every using 3:4 t '$title', x t 'y=x'
EOF


