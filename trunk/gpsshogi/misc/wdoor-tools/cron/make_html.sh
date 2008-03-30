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
  # rating
  cd $HOME/shogi/logs
  mkdir floodgate others  > /dev/null 2>&1;
  (cd $event; find -name "*.csa" -exec cp -p {} ../others/ \; )
  (cd others; find -name "*floodgate-*" -exec mv {} ../floodgate/ \;)
  # $HOME/bin/mk_rate others > $event/players-others.yaml
  $HOME/bin/mk_rate floodgate > /dev/null && $HOME/bin/mk_rate floodgate > $event/players-floodgate.yaml
  $HOME/bin/mk_rate2 floodgate > /dev/null && $HOME/bin/mk_rate2 floodgate > $event/players-floodgate14.yaml
  cd $HOME/shogi/logs/$event
  # $HOME/bin/mk_html --wdoor < players-others.yaml > players-others.html
  $HOME/bin/mk_html --wdoor < players-floodgate.yaml > players-floodgate.html
  $HOME/bin/mk_html --wdoor < players-floodgate14.yaml > players-floodgate14.html
}
go LATEST
# go 2008-02-03
