#!/bin/sh -

gnuplot <<EOF
set term postscript eps 22
set out 'proof-hist.eps'
set xlabel 'proof number'
set ylabel 'frequency'
set title 'histogram of proof numbers'
plot 'ps10-attack-positions-l-p.hist' t 'ps 10' w st, \
  'ps20-attack-positions-l-p.hist'  using (\$1+0.4):2 t 'ps 20' w st, \
  'ps40-attack-positions-l-p.hist'  using (\$1+0.8):2 t 'ps 40' w st

set out 'disproof-hist.eps'
set xlabel 'disproof number'
set title 'histogram of disproof numbers'
plot 'ps10-attack-positions-l-d.hist' t 'ps 10' w st, \
  'ps20-attack-positions-l-d.hist' using (\$1+0.4):2 t 'ps 20' w st, \
  'ps40-attack-positions-l-d.hist' using (\$1+0.8):2 t 'ps 40' w st
EOF
