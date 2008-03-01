#!/bin/sh -
event=LATEST
cd $HOME/shogi/logs/$event
mkdir rating > /dev/null 2>&1;
today=`date "+%Y%m%d"`
cp players-floodgate.yaml rating/players-floodgate-$today.yaml
cp players-others.yaml rating/players-others-$today.yaml
$HOME/bin/mk_rate ../floodgate ../others > players.yaml
cd rating
$HOME/bin/players_graph.rb --output-dir g *.yaml
#
# clean up cache
cd $HOME/shogi/tools/view/cache
find . -name "*.svg" -ctime +1 -exec rm -f {} \;
