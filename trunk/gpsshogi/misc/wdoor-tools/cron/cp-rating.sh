#!/bin/sh -
event=LATEST
cd $HOME/shogi/logs/$event
mkdir rating > /dev/null 2>&1;
today=`date "+%Y%m%d"`
cp players-floodgate.yaml rating/players-floodgate-$today.yaml
cp players.yaml rating/players-$today.yaml
#
# clean up cache
cd $HOME/shogi/tools/view/cache
find . -name "*.svg" -ctime +1 -exec rm -f {} \;
