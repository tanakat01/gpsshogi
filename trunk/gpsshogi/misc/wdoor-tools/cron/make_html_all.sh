#!/bin/sh -
mkdir $HOME/shogi/logs/all/html > /dev/null 2>&1
cd $HOME/shogi/logs/
for d in 200*; do
  (cd $d && nice -20 find . -name "*.csa" -exec ruby $HOME/bin/eval_graph.rb --update {} \;)
done
cd $HOME/shogi/logs/all/html
perl -w ~/bin/summary.pl ../../200*
