#!/bin/sh
mkdir -p tmp
rm -f tmp/gps1out tmp/gps2out
touch -f tmp/gps1out tmp/gps2out
tail -f tmp/gps1out | ./sente -issente 0 -opname GPS2 -myname GPS1  >> tmp/gps1out  2> logs/`date +%Y%m%d%H%MGPS1`.log &
tail -f tmp/gps2out | ./sente -opname GPS1 -myname GPS2  >> tmp/gps2out  2> logs/`date +%Y%m%d%H%MGPS2`.log &
