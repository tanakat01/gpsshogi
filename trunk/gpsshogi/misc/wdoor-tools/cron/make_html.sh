#!/bin/sh -
mkdir $HOME/shogi/logs/LATEST/html > /dev/null 2>&1
cd $HOME/shogi/logs/LATEST
for i in *.csa; do
  if [ $i -nt $i.svg ]; then
    ruby ~/bin/eval_graph.rb --update $i
  fi
done
cd $HOME/shogi/logs/LATEST/html
perl -w ~/bin/summary.pl ../../LATEST
