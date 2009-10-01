#!/bin/sh -
event=LATEST
cd $HOME/shogi/logs/$event
mkdir rating > /dev/null 2>&1;
today=`date "+%Y%m%d"`
cp current-floodgate.yaml players-floodgate.yaml
cp current-floodgate14.yaml players-floodgate14.yaml
cp players-floodgate.yaml rating/players-floodgate-$today.yaml
cp players-floodgate14.yaml rating/players-floodgate14-$today.yaml
cp players-floodgate.html rating/players-floodgate-$today.html
cp players-floodgate14.html rating/players-floodgate14-$today.html
cp players-others.yaml rating/players-others-$today.yaml
cp players-others.html rating/players-others-$today.html
if $HOME/bin/mk_rate ../tmp/floodgate ../tmp/others > tmp-daily.yaml; then
  mv tmp-daily.yaml players.yaml
fi
cd rating
$HOME/bin/players_graph.rb --output-dir g *floodgate-*.yaml
#
