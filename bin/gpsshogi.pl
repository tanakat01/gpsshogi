#!/usr/bin/perl
use IPC::Open2;
use Getopt::Std;
use strict;
use IO::Handle;

require("ctime.pl");

#-- settings
my $line = "/dev/ttyS0";
my $speed = "1200";
my $gpsshogi="./gpsshogi";

#-- options to gpsshogi
my %opts=();
getopts("g:l:n:st:T:o",\%opts);

my $sente = defined $opts{s} ? '-s' : '';
my $node_limit = $opts{n} || 1600000;
my $table_limit = $opts{t} || 10000000;
my $time_limit = $opts{T} || 1500;
my $read_limit = $opts{l} || 2000;
my $eval_function = $opts{e} || 'progress';
my $game_name = $opts{g} || 'test';

my ($s,$m,$h,$D,$M,$Y) = localtime;
$Y +=1900;
my $time_string =
    sprintf "%04d%02d%02d%02d%02d%02d",$Y,$M,$D,$h,$m,$s;

mkdir "$game_name" || die 'cannot make directory';
mkdir "$game_name/logs" || die 'cannot make directory';
mkdir "$game_name/csa" || die 'cannot make directory';

my $cmd = "$gpsshogi -v -c -P ";
$cmd .= "$sente ";
$cmd .= "-o $game_name/csa/$time_string.csa ";
$cmd .= "-n $node_limit ";
$cmd .= "-t $table_limit ";
$cmd .= "-T $time_limit ";
$cmd .= "-l $read_limit ";
$cmd .= "-e $eval_function ";
$cmd .= "2> $game_name/logs/$time_string.log";

#-- open gpsshogi
my $pid=open2(\*RDR,\*WTR,$cmd) || die "could note start $cmd";
open(IN,"$line",);
open(OUT,"> $line",);
system("/bin/stty -brkint -icrnl ixoff -imaxbel -opost -onlcr -isig -icanon -iexten -echo -echoe -echok -echoctl -echoke $speed <$line");

open(ERR,"> $game_name/logs/$time_string.err");
ERR->autoflush(1);
print ERR "GPSSHOGI-START\n";

if ($sente eq '')
{
    print "gote\n";
    my $cominput=<IN>;
    print $cominput;
    print WTR $cominput;
    print ERR "RECV:$cominput".&ctime(time)."\n";
    if( $cominput =~ /\%/ ){ last; }
}
else
{
    print "sente\n";
}

while(1){
    my $yourinput=<RDR>;
    print  $yourinput;
    print OUT $yourinput;
    print ERR "SEND:$yourinput".&ctime(time)."\n";
    if( $yourinput =~ /\%/ ){ last; }

    my $cominput=<IN>;
    print $cominput;
    print WTR $cominput;
    print ERR "RECV:$cominput".&ctime(time)."\n";
    if( $cominput =~ /\%/ ){ last; }
}
close ERR;
print "end game\n";
