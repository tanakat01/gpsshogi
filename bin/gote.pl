#!/usr/bin/perl
$line = "/dev/ttyS0";
$speed = "1200";
$cmd="./sente -issente 0 -limit 1800 -usedatabase 1 2> logs/`date +%Y%m%d%H%M.log`";
use IPC::Open2;
$pid=open2(\*RDR,\*WTR,$cmd);
open(IN,"$line",);
open(OUT,">$line",);
system("/bin/stty -brkint -icrnl ixoff -imaxbel -opost -onlcr -isig -icanon -iexten -echo -echoe -echok -echoctl -echoke 1200 <$line");
while(1){
  my $cominput=<IN>;
  print "+$cominput";
  print WTR $cominput;
  break if $compinput =~ /^%/ ;
  my $yourinput=<RDR>;
  print  "+$yourinput";
  print OUT "$yourinput";
  break if $yourinput =~ /^%/ ;
}
