#!/usr/bin/perl
$line = "/dev/ttyS0";
$speed = "1200";
$cmd="./sente -issente 1 -limit 2200 -nodelimit 2000000 2> logs/`date +%Y%m%d%H%M.log`";
use IPC::Open2;
$pid=open2(\*RDR,\*WTR,$cmd);
open(IN,"$line",);
open(OUT,">$line",);
system("/bin/stty -brkint -icrnl ixoff -imaxbel -opost -onlcr -isig -icanon -iexten -echo -echoe -echok -echoctl -echoke 1200 <$line");

while(1){
    $yourinput=<RDR>;
    print  $yourinput;
    print OUT $yourinput;
    if( $yourinput =~ /\%/ ){ break; }
    
    $cominput=<IN>;
    print $cominput;
    print WTR $cominput;
    if( $cominput =~ /\%/ ){ break; }
}
print "end game\n";
