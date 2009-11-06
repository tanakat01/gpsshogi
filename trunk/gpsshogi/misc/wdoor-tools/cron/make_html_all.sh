#!/bin/sh -
renice 20 $$ >/dev/null 2>&1
HOME=/home/shogi-server
mkdir -p $HOME/www/all/html > /dev/null 2>&1
cd $HOME/www/all/html
nice perl -w ~/bin/summary.pl ../../x/20*/[0-9]*/[0-9]*  
