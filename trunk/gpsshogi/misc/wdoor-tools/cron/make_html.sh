#!/bin/sh -
today=`date "+%Y%m%d"`
go () {
  event=$1
  mkdir $HOME/shogi/logs/$event/html > /dev/null 2>&1
  cd $HOME/shogi/logs/$event/`date '+%Y/%m/%d'`
  for i in *.csa; do
    if [ $i -nt $i.svg ]; then
      nice ruby ~/bin/eval_graph.rb --update $i
    fi
  done
  cd $HOME/shogi/logs/$event/html
#  nice perl -w ~/bin/summary.pl ../../LATEST/2008/[0-9]*/[0-9]* ../../2008-02-09
  year=`date +%Y`
  month=`date +%m`
  nice perl -w ~/bin/summary.pl ../$year/$month/[0-9]* 
  # rating
  cd $HOME/shogi/logs
  # $HOME/bin/mk_rate others > $event/players-others.yaml
  rm tmp.yaml 2>/dev/null
  if $HOME/bin/mk_rate --fixed-rate-player gps_normal --fixed-rate 2150 tmp/floodgate > tmp.yaml; then
      cp -p tmp.yaml $event/current-floodgate.yaml
  fi
  if ruby1.9 $HOME/bin/csa-file-filter --within 14 tmp/floodgate | $HOME/bin/mk_rate --half-life-ignore 14 --fixed-rate-player gps_normal --fixed-rate 2150 > tmp.yaml; then
      cp -p tmp.yaml $event/current-floodgate14.yaml
      mv tmp.yaml $event/rating/players-floodgate14-$today.yaml
  fi
  cd $HOME/shogi/logs/$event
  # $HOME/bin/mk_html --footer $HOME/bin/wdoor-footer.html --wdoor < players-others.yaml > players-others.html
  $HOME/bin/mk_html --footer $HOME/bin/floodgate-footer.html --wdoor < current-floodgate.yaml > players-floodgate.html
  $HOME/bin/mk_html --footer $HOME/bin/floodgate-footer.html --wdoor < current-floodgate14.yaml > players-floodgate14.html
  $HOME/bin/floodgate-summary.pl floodgate-players.txt floodgate-history.txt
}
go LATEST
# go 2008-02-03

# clean up cache
cd $HOME/shogi/tools/view/cache
find . -name "*.svg" -ctime +0 -exec rm -f {} \;

#
$HOME/bin/floodgate-history.pl > /var/www/shogi/floodgate-history.html
