#!/usr/bin/perl
$line = "/dev/ttyS0";
$speed = "1200";
$cmd="./sente -limit 1600 2> logs/`date +%Y%m%d%H%M.log`";
use IPC::Open2;
$pid=open2(\*RDR,\*WTR,$cmd);
open(IN,"$line",);
open(OUT,">$line",);
open(OUT2,">hoge.log");
system("/bin/stty -brkint -icrnl ixoff -imaxbel -opost -onlcr -isig -icanon -iexten -echo -echoe -echok -echoctl -echoke 1200 <$line");

while(1){
  my $yourinput=<RDR>;
  print  $yourinput;
  print OUT $yourinput;
  print OUT2 $yourinput;
  if( $yourinput =~ /^%/ ){ break; }

  my $cominput=<IN>;
  print $cominput;
  print WTR $cominput;
  print OUT2 $cominput;
  if( $cominput =~ /^%/ ){ break; }
}
print OUT2 "end!";
