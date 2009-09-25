#!/usr/bin/perl -w
use strict;
use Getopt::Std;
use NKF;
use Net::Twitter;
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
# 2009-07-30 第50期王位戦第3局
# ./analyze.pl -u http://www.kobe-np.co.jp/50oui/text.html -S 180 -s 30 -t title -k 27167
# ./analyze.pl -u http://www4.kobe-np.co.jp/50oui/kifu/ -S 180 -s 42 -t title -k 27167 -R
# 2009-08-01 第3回朝日杯将棋オープン戦一次予選 2009年8月1日　北浜健介七段 − 金内辰明アマ
# ./analyze.pl -u http://live3.shogi.or.jp/asahi/kifu/data/20090801asahi_11.kif -S 90 -s 30 -t title -k 27167 -T
# 2009-08-03 第3回朝日杯将棋オープン戦一次予選 飯塚祐紀六段 - 長岡俊勝アマ
# ./analyze.pl -u http://live3.shogi.or.jp/asahi/kifu/data/20090803asahi_11.kif -S 90 -s 30 -t title -k 6597
# 2009-08-04 第５０期王位戦 第４局
# ./analyze.pl -u http://event.nishinippon.co.jp/shogi/oui/50oui/kifu/2009oui.kif -S 180 -s 30 -t title -k 6597
# 2009-08-07 第22期竜王戦決勝トーナメント 羽生善治名人　対　森内俊之九段
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090807.kif -S 250 -s 30 -t title -k 6597
# 2009-08-10 第22期竜王戦決勝トーナメント 深浦康市王位　対　久保利明棋王
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090810.kif -S 180 -s 30 -t title -k 6597
# 2009-08-15 第3回朝日杯将棋オープン戦一次予選 千葉幸生五段 − 清水上徹アマ
# ./analyze.pl -u http://live3.shogi.or.jp/asahi/kifu/data/20090815asahi_11.kif -S 120 -s 25 -t title -k 24547
# 第3回朝日杯将棋オープン戦一次予選 上野裕和五段 − 清水上徹アマ
# ./analyze.pl -u http://live3.shogi.or.jp/asahi/kifu/data/20090815asahi_12.kif -S 120 -s 25 -t title -k 24547
# 2009-08-17 第22期竜王戦決勝トーナメント　挑戦者決勝決定三番勝負
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090817.kif -S 180 -s 20 -t title -k 27385
# 2009-08-18 第58期王座戦一次予選 塚田泰明九段　対　石橋幸緒女流王位
# ./analyze.pl -u http://live3.shogi.or.jp/ouza/kifu/data/ouza20090818.kif -S 180 -s 20 -t title -k 27385
# 2009-08-20 第50期王位戦 第5局 http://www3.topics.or.jp/50oui/kifu/
# ./analyze.pl -u http://www3.topics.or.jp/50oui/kifu/ -S 180 -s 40 -t title -k 10711
# 2009-09-01 第22期竜王戦　挑戦者決定三番勝負 〔第2局〕　深浦康市王位　対　森内俊之九段
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090901.kif -S 180 -s 25 -t title -k 30438
# 2009-09-04 第57期王座戦五番勝負第1局 羽生善治王座　対　山崎隆之七段
# ./analyze.pl -u http://live3.shogi.or.jp/ouza/kifu/data/ouza20090904.kif -S 180 -s 15 -t title -k 30438
# 2009-09-08 第５０期王位戦　第６局 先手 木村一基八段  後手 深浦康市王位
# ./analyze.pl -u http://www.chunichi.co.jp/s/igo-shogi/shogi/kifu/s1205.html  -S 180 -s 30 -t title -k 32169
# 2009-09-11 第22期竜王戦　挑戦者決定三番勝負 〔第3局〕　深浦康市王位　対　森内俊之九段
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090911.kif  -S 180 -s 48 -t title -k 32169
# 2009-09-15 第57期王座戦五番勝負第2局 羽生善治王座　対　山崎隆之七段
# ./analyze.pl -u http://live3.shogi.or.jp/ouza/kifu/data/ouza20090916.kif  -S 180 -s 30 -t title -k 32169
# 2009-09-18 第3回朝日杯将棋オープン戦一次予選 宮田敦史五段-長岡俊勝アマ
# ./analyze.pl -u http://live3.shogi.or.jp/asahi/kifu/data/20090918asahi_11.kif -S 120 -s 35 -t title
# 2009-09-23 第3回朝日杯将棋オープン戦一次予選 松本佳介六段-清水上徹アマ
# ./analyze.pl -u http://live3.shogi.or.jp/asahi/kifu/data/20090923asahi_11.kif -S 120 -s 35 -t title
# 2009-09-25 第57期王座戦五番勝負第3局 羽生善治王座 対 山崎隆之七段
# ./analyze.pl -u http://live3.shogi.or.jp/ouza/kifu/data/ouza20090925.kif -S 180 -s 20 -t title

my $name = "gpsshogi";
my $name_en = "gpsshogi_en";
open(PASS, "passwd") || die "open $!";
my $pass = <PASS>;
close PASS;
my $dryrun = ! defined $options{T};

my $twit = Net::Twitter->new({username=>$name, password=>$pass});
my $twit_en = Net::Twitter->new({username=>$name_en, password=>$pass});

sub say ($) {
  my ($original) = @_;
  my $content = nkf("-w", $original);
  print STDERR "\nSEND $name:$content\n\n";
  return
    if ($dryrun);
  foreach my $i (1..3) {
    my $ret = $twit->update({status => $content});
    sleep 2;
    return $ret;
    print STDERR "failed $i\n";
  }
}
sub say_en ($) {
  my ($content) = @_;
  print STDERR "\nSEND $name_en:$content\n\n";
  return
    if ($dryrun);
  foreach my $i (1..3) {
    my $ret = $twit_en->update({status => $content});
    sleep 2;
    return $ret;
    print STDERR "failed $i\n";
  }
}

sub announce_title ($$$) {
  my ($title, $url, $seconds, $cont) = @_;
  open (PROG, "./analyze-kif --version|") || die "open $!";
  my $version = <PROG>; chomp $version;
  close PROG;
  my $name = "gpsshogi ";
  if ($cont) {
    $name = " ( " . $name;
    # $url = $url . " ) ";
    $url = ")";
  } else {
    $url = "";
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
  if ($url =~ /.kif$/) {
    system("curl", "-o", $out, $url);
    return resignedkif($out);
  }
  # 王位戦用 javascript解析
  my $tmpfile = "tmp";
  system("curl", "-o", $tmpfile, $url);
  open (TMP, "/usr/bin/nkf -e $tmpfile|") || die "open $!";
  open (OUT, "|/usr/bin/nkf -s >$out") || die "open $!";
  print OUT "# KIFU\n";
  my @file=("０", "１", "２", "３", "４", "５", "６", "７", "８", "９");
  my @rank=("零", "一", "二", "三", "四", "五", "六", "七", "八", "九");
  my @koma=("", "歩", "と", "香", "成香", "桂", "成桂",
	    "銀",		# 7
	    "成銀",
	    "角", 		# 9
	    "馬",
	    "飛",
	    "竜",
	    "金", # 13,
	    "成金?",
	    "玉");
  while (<TMP>) {
    next unless / *te\[[0-9]+\]= *([0-9]+); *co\[[0-9]+\]=[0-9]; *ki\[[0-9]+\]=([0-9]+); *fx\[[0-9]+\]=([0-9]+); *fy\[[0-9]+\]=([0-9]+); *tx\[[0-9]+\]=([0-9]); *ty\[[0-9]+\]=([0-9]); *na\[[0-9]+\]=([0-9]);/;
    my ($number, $ptype, $fromx, $fromy, $tox, $toy, $promote) = ($1, $2, $3, $4, $5, $6, $7);
    if ($fromx < 10) {
      printf(OUT "%4d %s%s%s(%d%d)\n", $number, $file[$tox], $rank[$toy],
	     $koma[$ptype].($promote?"成" : ""), $fromx, $fromy);
    } else {
      printf(OUT "%4d %s%s%s\n", $number, $file[$tox], $rank[$toy], $koma[$ptype]."打");
    }
  }
  close OUT;
  close TMP;
  return 0;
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

# my $kif = ($url =~ /.kif$/) ? "target.kif" : "target.ki2";
my $kif = "target.kif";

&announce_title($title, $url, $seconds, 0)
  unless $silent_rejume;
my $last_announce = time();
my $last_announce_move = $start;
my $move = $start;
my $resigned = 0;
my $sleep_count = 0;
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
      # recorddb
      if ( ! -r $infofile && $move % 5 == 0) {
	open(DB, "./querydb.pl $kif $move|") || die "open $!";
	my @db = <DB>;
	close DB;
	my $contents = join("", @db);
	if ($contents) {
	  $contents = nkf("-w", $contents);
	  my $dbfile = sprintf("recorddb%03d.txt", $move);
	  open(DBOUT, "> $dbfile") || die "open $!";
	  print DBOUT $contents;
	  close DBOUT;
	  say("* ".$contents);
	}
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
      $sleep_count = -1;
    } else {
      ++$sleep_count;
    }
  }
  if ($kill_process) {
    print STDERR "sending kill CONT to $kill_process\n";
    kill "CONT" => $kill_process;
  }
  exit if ($status == 1 || $resigned);

  if ($sleep_count >= 1) {
    my $wait = $sleep_count*10;
    $wait = 120 if ($wait > 120);
    print STDERR "\nWAIT $wait seconds for kif update\n\n";
    sleep $wait;
  }
}
