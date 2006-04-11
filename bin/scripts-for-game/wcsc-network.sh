#!/bin/bash -
# policy: comment out/in 
echo $0

server="gserver.computer-shogi.org"
#server='wdoor.c.u-tokyo.ac.jp' # for test

table_size=10000000 # for 6GB

export TABLE_SIZE=$table_size
export TABLE_RECORD_LIMIT=-6 #-5? 

export SHOGIUSER=TeamGPS
export SHOGIPASS=os4QRTvls

#export CHALLENGE=t
export SERVER=$server;
export LIMIT=1400
export GPSOPTS="-P1"

exec ./network.pl
