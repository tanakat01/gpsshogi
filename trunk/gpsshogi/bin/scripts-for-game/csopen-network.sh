#!/bin/bash -
# policy: comment out/in 
echo $0

#server='192.168.0.1' # for gpw
#server='wdoor.c.u-tokyo.ac.jp' # for test
server="gserver.computer-shogi.org"

table_size=1200000 # for 8GB?

export TABLE_SIZE=$table_size
export TABLE_RECORD_LIMIT=1  

export SHOGIUSER=TeamGPS
export SHOGIPASS=os4QRTvls
#export SHOGIPASS=gps-1500-0

#export CHALLENGE=t
export SERVER=$server;
export LIMIT=1400
export GPSOPTS="-a -P -m35 -N4"

exec ./network.pl
