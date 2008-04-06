#!/bin/bash -
# policy: comment out/in 
echo $0

#server='192.168.0.1' # for gpw
#server='wdoor.c.u-tokyo.ac.jp' # for test
server="gserver.computer-shogi.org"

#table_size=150000 # for 1GB
#table_size=300000 # for 2GB
table_size=10000000 # for 6GB

export TABLE_SIZE=$table_size
export TABLE_RECORD_LIMIT=-6 #-5? 

export SHOGIUSER=testgps
export SHOGIPASS=hogetaro

#export CHALLENGE=t
export SERVER=$server;
export LIMIT=1400
export GPSOPTS="-m35 -N1"

exec ./network.pl
