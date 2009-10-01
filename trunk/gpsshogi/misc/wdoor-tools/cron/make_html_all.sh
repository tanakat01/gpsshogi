#!/bin/sh -
mkdir $HOME/shogi/logs/all/html > /dev/null 2>&1
cd $HOME/shogi/logs/
#for d in 2008; do
#  (cd $d && nice -20 find . -name "*.csa" -exec ruby $HOME/bin/eval_graph.rb --update {} \;)
#done
cd $HOME/shogi/logs/all/html
nice perl -w ~/bin/summary.pl ../../200[78]* ../../x/20*/[0-9]*/[0-9]*  
