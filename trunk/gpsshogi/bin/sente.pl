#!/usr/local/bin/perl
$line = "/dev/cua/a";
$speed = "1200";
$cmd="/usr/local/bin/ssh -1 gps.tanaka.ecc.u-tokyo.ac.jp \"/home/ktanaka/work/osl/sample/sente 2>/tmp/soko.log\"";
use IPC::Open2;
$pid=open2(\*RDR,\*WTR,$cmd);
open(IN,"$line",);
open(OUT,">$line",);
system("/bin/stty -brkint -icrnl ixoff -imaxbel -opost -onlcr -isig -icanon -iexten -echo -echoe -echok -echoctl -echoke 1200 <$line");
while(1){
  my $yourinput=<RDR>;
  print  "Send: $yourinput";
  print OUT "$yourinput";
  my $cominput=<IN>;
  print "Rec: $cominput";
  print WTR $cominput;
}
