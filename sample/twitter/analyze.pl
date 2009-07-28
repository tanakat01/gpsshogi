#!/usr/bin/perl -w
use strict;
use Getopt::Std;
use NKF;
use URI::Escape;
my %options;
getopts('k:u:S:s:e:Tt:R', \%options);

# -T write twitter, -k stopprocess
# ./analyze.pl -u http://live3.shogi.or.jp/kisei/kifu/data/kisei20090717.kif -S 20 -s 35 -e 36
# ./analyze.pl -u http://www5.hokkaido-np.co.jp/50oui-challenge/text.php -S 20 -s 35 -e 36
# 2009-07-21 echo '2009年7月21日　第22期竜王戦決勝トーナメント 羽生善治名人　対　片上大輔六段' > title
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090721.kif -S 120 -s 35 -e 36 -t title -k 12557
# 2009-07-22 王位戦
# ./analyze.pl -u http://topics.hokkaido-np.co.jp/50oui-2/2009oui2.kif -S 300 -s 25 -t title -k 12557
# 2009-07-23 第22期竜王戦決勝トーナメント 松尾歩七段　対　豊島将之五段
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090723.kif -S 60 -s 75 -t title -k 12557
# 2009-07-25 第3期マイナビ女子オープン予選 先手：里見香奈倉敷藤花 後手：石橋幸緒女流王位
# 103手目まで91手目の指手の棋譜の記載に誤り
# ./analyze.pl -u http://mynavi-open.jp/090725/090725_1-1_b.kif -S 30 -s 43 -t title -k 12557
# 2009-07-27 第57期王座戦挑戦者決定戦 中川大輔七段　対　山崎隆之七段
# ./analyze.pl -u http://live3.shogi.or.jp/ouza/kifu/data/ouza20090727.kif -S 120 -s 20 -t title -k 27167
# 2009-07-28 第22期竜王戦決勝トーナメント 久保利明棋王　対　松尾歩七段
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090728.kif -S 120 -s 20 -t title -k 27167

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
  sleep 1;
}
sub say_en ($) {
  my ($original) = @_;
  my $content = uri_escape($original);
  print STDERR "\nSEND $name_en:$content ($original)\n\n";
  system("curl", "-u", "$name_en:$pass", "-d", "status=$content", "http://twitter.com/statuses/update.json")
    unless $dryrun;
  sleep 1;
}

sub announce_title ($$$) {
  my ($title, $url, $seconds, $cont) = @_;
  open (PROG, "./analyze-kif --version|") || die "open $!";
  my $version = <PROG>; chomp $version;
  close PROG;
  my $name = "gpsshogi ";
  if ($cont) {
    $name = " ( " . $name;
    $url = $url . " ) ";
  }
  say($name . $version . " (max " . $seconds . " sec)  \n" . $title . " " . $url);
  say_en($name . $version . " (max " . $seconds . " sec)  \n" . " " . $url);
}


sub resignedkif ($) {
  my ($kif) = @_;
  my $ret = 0;
  open (KIF, $kif) || die $!;
  while (my $line=<KIF>) {
    my $euc = nkf("-e",$line);
    if ($euc =~ /^ *[0-9]+ *投了/) {
      $ret = 1;
      last;
    }
  }
  close KIF;
  return $ret;
}

sub updatekif ($$) {
  # 柿木形式
  my ($url,$out) = @_;
  if ($out =~ /.kif$/) {
    system("curl", "-o", $out, $url);
    return resignedkif($out);
  }
  die "unsupported $out" unless $out =~ /.ki2$/;
  # 王位戦用 千日手非対応
  # e.g., http://www5.hokkaido-np.co.jp/50oui-challenge/text.php
  my ($black, $white) = ("▲", "△");
  my $w3m_command = "/usr/bin/w3m -halfdump -o ext_halfdump=1 -o strict_iso2022=0 -o fix_width_conv=1 -o use_jisx0201=0 -o ucs_conv=1 -O EUC-JP -T text/html -t 8 -cols 72 -o display_image=off";
  open (URL, "$w3m_command $url|") || die "open $!";
  my @all = <URL>;
  close URL;
  @all = grep { /^\|[0-9]+\|/ } map { s/<[^>]*>//g; s/ +//g; s/　+//g; chomp; $_ } @all;
  @all = map { s/^\|//; s/\|\|/|/g; s/\|$//; $_; } join("", @all);
  @all = split(/\|/, join("", @all));

  my $resigned = 0;
  open (OUT, "| /usr/bin/nkf -s > $out") || die "open $!";
  while (@all) {
    my $n = shift @all;
    my $move = shift @all;
    $move =~ s/[0-9]//g;
    if ($move =~ /投了/) {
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

&announce_title($title, $url, $seconds, 0)
  unless $silent_rejume;
my $last_announce = time();
my $last_announce_move = $start;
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
    $status = system("./analyze-kif", "-i", "1", "-f", $kif, "-m", $move, "-S", $seconds);
    if ($status == 0) {
      # root info
      my $infofile = sprintf("info%03d.txt", $move);
      if ( -r $infofile) {
	open(INFO, $infofile) || die "open $!";
	my @info = <INFO>;
	close INFO;
	say(join("", @info));
      }
      my $infofile_en = sprintf("info%03d-en.txt", $move);
      if ( -r $infofile_en) {
	open(INFO, $infofile_en) || die "open $!";
	my @info_en = <INFO>;
	close INFO;
	say_en(join("", @info_en));
      }

      # search result
      my $now = time();
      if ($now - $last_announce > 60*60*2
	  || $move >= $last_announce_move + 20) {
	&announce_title($title, $url, $seconds, 1);
	$last_announce = $now;
	$last_announce_move = $move;
      }
      $status = system("./analyze-kif", "-f", $kif, "-m", $move, "-S", $seconds);
      warn "status changed? $status" if $status;
      my $retfile = sprintf("analyses%03d.txt", $move);
      open(RET, $retfile) || die "open $!";
      my @ret = <RET>;
      close RET;
      say(join("", @ret));

      my $retfile_en = sprintf("analyses%03d-en.txt", $move);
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
