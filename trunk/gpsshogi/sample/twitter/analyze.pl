#!/usr/bin/perl -w
use strict;
use Getopt::Std;
use NKF;
my %options;
getopts('k:u:S:s:e:Tt:R', \%options);

# -T write twitter, -k stopprocess
# ./analyze.pl -u http://live3.shogi.or.jp/kisei/kifu/data/kisei20090717.kif -S 20 -s 35 -e 36
# ./analyze.pl -u http://www5.hokkaido-np.co.jp/50oui-challenge/text.php -S 20 -s 35 -e 36
# 2009-07-21 echo '2009«Ø7∑Ó21∆¸°°¬Ë22¥¸Œµ≤¶¿Ô∑Ëæ°•»°º• •·•Û•» ±©¿∏¡±º£ÃæøÕ°°¬–°° “æÂ¬Á Âœª√ ' > title
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090721.kif -S 120 -s 35 -e 36 -t title -k 12557

my $name = "gpsshogi";
my $name_en = "gpsshogi_en";
open(PASS, "passwd") || die "open $!";
my $pass = <PASS>;
close PASS;
my $dryrun = ! defined $options{T};

sub say ($) {
  my ($content) = @_;
  print STDERR "\nSEND $name:$content\n\n";
  system("curl", "-u", "$name:$pass", "-d", "status=$content", "http://twitter.com/statuses/update.json")
    unless $dryrun;
}
sub say_en ($) {
  my ($content) = @_;
  print STDERR "\nSEND $name_en:$content\n\n";
  system("curl", "-u", "$name_en:$pass", "-d", "status=$content", "http://twitter.com/statuses/update.json")
    unless $dryrun;
}

sub resignedkif ($) {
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

sub updatekif ($$) {
  # ≥¡Ã⁄∑¡º∞
  my ($url,$out) = @_;
  if ($out =~ /.kif$/) {
    system("curl", "-o", $out, $url);
    return resignedkif($out);
  }
  die "unsupported $out" unless $out =~ /.ki2$/;
  # ≤¶∞Ã¿ÔÕ— ¿È∆¸ºÍ»Û¬–±˛
  # e.g., http://www5.hokkaido-np.co.jp/50oui-challenge/text.php
  my ($black, $white) = ("¢•", "¢§");
  my $w3m_command = "/usr/bin/w3m -halfdump -o ext_halfdump=1 -o strict_iso2022=0 -o fix_width_conv=1 -o use_jisx0201=0 -o ucs_conv=1 -O EUC-JP -T text/html -t 8 -cols 72 -o display_image=off";
  open (URL, "$w3m_command $url|") || die "open $!";
  my @all = <URL>;
  close URL;
  @all = grep { /^\|[0-9]+\|/ } map { s/<[^>]*>//g; s/ +//g; s/°°+//g; chomp; $_ } @all;
  @all = map { s/^\|//; s/\|\|/|/g; s/\|$//; $_; } join("", @all);
  @all = split(/\|/, join("", @all));

  my $resigned = 0;
  open (OUT, "| /usr/bin/nkf -s > $out") || die "open $!";
  while (@all) {
    my $n = shift @all;
    my $move = shift @all;
    $move =~ s/[0-9]//g;
    if ($move =~ /≈ÍŒª/) {
      $resigned = 1;
      last;
    }
    print OUT (($n % 2) ? $black : $white);
    print OUT "$move\n";
  }
  close OUT;
  return $resigned;
}

my $url = $options{u};
my $seconds = $options{S};
my $start = $options{s} || 35;
my $end = $options{e} || 350;
my $titlefile = $options{t};
my $kill_process = $options{k};
my $silent_rejume = $options{R};

exit 1
  unless ($url && $seconds && $titlefile);
open (TITLE, "/usr/bin/nkf -w $titlefile|") || die "open $!";
my $title = <TITLE>;
close TITLE;

my $kif = ($url =~ /.kif$/) ? "target.kif" : "target.ki2";
open (PROG, "./analyze-kif --version|") || die "open $!";
my $version = <PROG>; chomp $version;
close PROG;
say("gpsshogi ". $version . " (" . $seconds . " sec)  \n" . $title . " " . $url)
  unless $silent_rejume;
say_en("gpsshogi ". $version . " (" . $seconds . " sec)  \n" . " " . $url)
  unless $silent_rejume;
my $move = $start;
my $resigned = 0;
while ($move < $end) {
  $resigned = updatekif($url, $kif);
  print STDERR "finish? " . $resigned . "\n";
  my $status = 0;

  if ($kill_process) {
    print STDERR "sending kill STOP to $kill_process\n";
    kill "STOP" => $kill_process;
  }

  while ($status == 0 && $move < $end) {
    print STDERR "\nGO $move\n\n";
    $status = system("./analyze-kif", "-f", $kif, "-m", $move, "-S", $seconds);
    if ($status == 0) {
      my $retfile = "analyses".$move.".txt";
      open(RET, $retfile) || die "open $!";
      my @ret = <RET>;
      close RET;
      say(join("", @ret));

      my $retfile_en = "analyses".$move."-en.txt";
      open(RET, $retfile_en) || die "open $!";
      my @ret_en = <RET>;
      close RET;
      say_en(join("", @ret_en));

      ++$move;
    }
  }
  if ($kill_process) {
    print STDERR "sending kill CONT to $kill_process\n";
    kill "CONT" => $kill_process;
  }
  exit if ($status == 1 || $resigned);

  print STDERR "\nWAIT for kif update\n\n";
  sleep 30;
}
