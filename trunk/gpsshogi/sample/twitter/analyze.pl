#!/usr/bin/perl -w
use strict;
use Getopt::Std;
use NKF;
my %options;
getopts('u:S:s:e:', \%options);

# ./analyze.pl -u http://live3.shogi.or.jp/kisei/kifu/data/kisei20090717.kif -S 20 -s 35 -e 40

my $name = "gpsshogi";
open(PASS, "passwd") || die "open $!";
my $pass = <PASS>;
close PASS;

sub say ($) {
  my ($content) = @_;
  print STDERR "\nSEND:$content\n\n";
  system("curl", "-u", "$name:$pass", "-d", "status=$content", "http://twitter.com/statuses/update.json");
}
sub updatekif ($$) {
  my ($url,$out) = @_;
  system("curl", "-o", $out, $url);
}
sub resigned ($) {
  my ($kif) = @_;
  my $ret = 0;
  open (KIF, $kif) || die $!;
  while (my $line=<KIF>) {
    my $euc = nkf("-e",$line);
    if ($euc =~ /^ *[0-9]+ *≈ÍŒª/) {
      $ret = 1;
      last;
    }
  }
  close KIF;
  return $ret;
}

my $url = $options{u};
my $seconds = $options{S};
my $start = $options{s} || 35;
my $end = $options{e} || 350;

exit 1
  unless ($url && $seconds);

my $kif = "target.kif";
open (PROG, "./analyze-kif --version|") || die "open $!";
my $version = <PROG>; chomp $version;
close PROG;
say("gpsshogi ". $version . " (" . $seconds . " sec)\n" . $url);
my $move = $start;
while ($move < $end) {
  updatekif($url, $kif);
  print STDERR "finish? " . resigned($kif) . "\n";
  my $status = 0;
  while ($status == 0 && $move < $end) {
    print STDERR "\nGO $move\n\n";
    $status = system("./analyze-kif", "-f", $kif, "-m", $move, "-S", $seconds);
    if ($status == 0) {
      my $retfile = "analyses".$move.".txt";
      open(RET, $retfile) || die "open $!";
      my @ret = <RET>;
      close RET;
      say(join("", @ret));
      ++$move;
    }
  }
  exit
    if ($status == 1 || resigned($kif));
  sleep 120;
}
