#!/usr/bin/perl -w
use strict;
use NKF;
my ($kif, $moves) = @ARGV;

my $query = "../recorddb/query";
print STDERR "$query -d ../recorddb/all.tch -m $moves $kif\n";
open (ALL, "$query -d ../recorddb/all.tch -m $moves $kif|") || die $!;
my ($black_win, $black_loss) = split(/\s+/, <ALL>);
close ALL;

exit 0
  if ($black_win == 0 && $black_loss == 0);

if ($black_win + $black_loss > 20) {
  print "多くの対局に現れている局面． \n";
  if ($black_win*1.0 / ($black_win + $black_loss) > 0.55)
    print "勝率は先手が若干有利か． \n";
}
elsif ($black_win + $black_loss > 1) {
  print "依然，前例のある局面． \n";
}

open (GPS, "$query -d ../recorddb/floodgate.tch -m $moves $kif|") || die $!;
my ($black_com_win, $black_com_loss, $black_gps_win, $black_gps_loss) = split(/\s+/, <GPS>);
close GPS;

exit 0
  if ($black_com_win == 0 && $black_com_loss == 0);
printf "GPS将棋対Bonanzaの対局では，先手がGPS将棋で先手の%d勝%d敗．先手がBonanzaで先手の%d勝%d敗． \n",
  $black_gps_win, $black_gps_loss, ($black_com_win - $black_gps_win), ($black_com_loss - $black_gps_loss);
