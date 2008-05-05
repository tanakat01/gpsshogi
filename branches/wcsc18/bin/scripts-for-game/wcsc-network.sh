#!/bin/bash -
# policy: comment out/in 
echo $0

xset -dpms

server=192.168.0.1

#server="gserver.computer-shogi.org"
#server='wdoor.c.u-tokyo.ac.jp' # for test

#table_size=10000000 # for 6GB

#export TABLE_SIZE=$table_size
#export TABLE_RECORD_LIMIT=-2 #-5? 

export SHOGIUSER=TeamGPS
export SHOGIPASS=os4QRTvls
#export SHOGIUSER=TestGPS
#export SHOGIPASS=hogetaro
#export SHOGIPASS=gps-1500-0 # for wdoor test

#export CHALLENGE=t
export SERVER=$server;
export LIMIT=1600
export GPSOPTS="-a -P -m35 --enable-determinate 1 --opening-file joseki-small3.dat"

exec ./network.pl
