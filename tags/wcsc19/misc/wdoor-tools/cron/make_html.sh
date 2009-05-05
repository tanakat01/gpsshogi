#!/bin/sh -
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
  nice perl -w ~/bin/summary.pl ../../LATEST/2008/[0-9]*/[0-9]* ./../2008-02-09
  # rating
  cd $HOME/shogi/logs
  # $HOME/bin/mk_rate others > $event/players-others.yaml
  nice $HOME/bin/mk_rate tmp/floodgate > /dev/null  && nice $HOME/bin/mk_rate tmp/floodgate > $event/current-floodgate.yaml
  nice $HOME/bin/mk_rate2 tmp/floodgate > /dev/null && nice $HOME/bin/mk_rate2 tmp/floodgate > $event/current-floodgate14.yaml
  cd $HOME/shogi/logs/$event
  # $HOME/bin/mk_html --wdoor < players-others.yaml > players-others.html
  nice $HOME/bin/mk_html --wdoor < current-floodgate.yaml > players-floodgate.html
  nice $HOME/bin/mk_html --wdoor < current-floodgate14.yaml > players-floodgate14.html
}
go LATEST
# go 2008-02-03
