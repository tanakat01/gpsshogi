#!/bin/sh -
go () {
  event=$1
  mkdir $HOME/shogi/logs/$event/html > /dev/null 2>&1
  cd $HOME/shogi/logs/$event
  for i in *.csa; do
    if [ $i -nt $i.svg ]; then
      ruby ~/bin/eval_graph.rb --update $i
    fi
  done
  cd $HOME/shogi/logs/$event/html
  perl -w ~/bin/summary.pl ../../$event
  # all rating
  cd $HOME/shogi/logs
  $HOME/bin/mk_rate 200[78]* > $event/players.yaml
  cd $HOME/shogi/logs/$event
  $HOME/bin/mk_html < players.yaml > players.html
  # fladgate rating
  cd $HOME/shogi/logs
  mkdir floodgate  > /dev/null 2>&1;
  cp $event/*floodgate* floodgate/
  $HOME/bin/mk_rate floodgate > $event/players-floodgate.yaml
  cd $HOME/shogi/logs/$event
  $HOME/bin/mk_html < players-floodgate.yaml > players-floodgate.html

}
go LATEST
go 2008-02-03
