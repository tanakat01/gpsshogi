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
# 2009-07-21 echo '2009Ç¯7·î21Æü¡¡Âè22´üÎµ²¦Àï·è¾¡¥È¡¼¥Ê¥á¥ó¥È ±©À¸Á±¼£Ì¾¿Í¡¡ÂĞ¡¡ÊÒ¾åÂçÊåÏ»ÃÊ' > title
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090721.kif -S 120 -s 35 -e 36 -t title -k 12557
# 2009-07-22 ²¦°ÌÀï
# ./analyze.pl -u http://topics.hokkaido-np.co.jp/50oui-2/2009oui2.kif -S 300 -s 25 -t title -k 12557
# 2009-07-23 Âè22´üÎµ²¦Àï·è¾¡¥È¡¼¥Ê¥á¥ó¥È ¾¾ÈøÊâ¼·ÃÊ¡¡ÂĞ¡¡Ë­Åç¾­Ç·¸ŞÃÊ
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090723.kif -S 60 -s 75 -t title -k 12557
# 2009-07-25 Âè3´ü¥Ş¥¤¥Ê¥Ó½÷»Ò¥ª¡¼¥×¥óÍ½Áª Àè¼ê¡§Î¤¸«¹áÆàÁÒÉßÆ£²Ö ¸å¼ê¡§ÀĞ¶¶¹¬½ï½÷Î®²¦°Ì
# 103¼êÌÜ¤Ş¤Ç91¼êÌÜ¤Î»Ø¼ê¤Î´ıÉè¤Îµ­ºÜ¤Ë¸í¤ê
# ./analyze.pl -u http://mynavi-open.jp/090725/090725_1-1_b.kif -S 30 -s 43 -t title -k 12557
# 2009-07-27 Âè57´ü²¦ºÂÀïÄ©Àï¼Ô·èÄêÀï ÃæÀîÂçÊå¼·ÃÊ¡¡ÂĞ¡¡»³ºêÎ´Ç·¼·ÃÊ
# ./analyze.pl -u http://live3.shogi.or.jp/ouza/kifu/data/ouza20090727.kif -S 120 -s 20 -t title -k 27167
# 2009-07-28 Âè22´üÎµ²¦Àï·è¾¡¥È¡¼¥Ê¥á¥ó¥È µ×ÊİÍøÌÀ´ı²¦¡¡ÂĞ¡¡¾¾ÈøÊâ¼·ÃÊ
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090728.kif -S 120 -s 20 -t title -k 27167
# 2009-07-30 Âè50´ü²¦°ÌÀïÂè3¶É
# ./analyze.pl -u http://www.kobe-np.co.jp/50oui/text.html -S 180 -s 30 -t title -k 27167
# ./analyze.pl -u http://www4.kobe-np.co.jp/50oui/kifu/ -S 180 -s 42 -t title -k 27167 -R
# 2009-08-01 Âè3²óÄ«ÆüÇÕ¾­´ı¥ª¡¼¥×¥óÀï°ì¼¡Í½Áª 2009Ç¯8·î1Æü¡¡ËÌÉÍ·ò²ğ¼·ÃÊ ¡İ ¶âÆâÃ¤ÌÀ¥¢¥Ş
# ./analyze.pl -u http://live3.shogi.or.jp/asahi/kifu/data/20090801asahi_11.kif -S 90 -s 30 -t title -k 27167 -T
# 2009-08-03 Âè3²óÄ«ÆüÇÕ¾­´ı¥ª¡¼¥×¥óÀï°ì¼¡Í½Áª ÈÓÄÍÍ´µªÏ»ÃÊ - Ä¹²¬½Ó¾¡¥¢¥Ş
# ./analyze.pl -u http://live3.shogi.or.jp/asahi/kifu/data/20090803asahi_11.kif -S 90 -s 30 -t title -k 6597
# 2009-08-04 Âè£µ£°´ü²¦°ÌÀï Âè£´¶É
# ./analyze.pl -u http://event.nishinippon.co.jp/shogi/oui/50oui/kifu/2009oui.kif -S 180 -s 30 -t title -k 6597
# 2009-08-07 Âè22´üÎµ²¦Àï·è¾¡¥È¡¼¥Ê¥á¥ó¥È ±©À¸Á±¼£Ì¾¿Í¡¡ÂĞ¡¡¿¹Æâ½ÓÇ·¶åÃÊ
# ./analyze.pl -u http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090807.kif -S 250 -s 30 -t title -k 6597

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
    if ($euc =~ /^ *[0-9]+ *ÅêÎ»/) {
      $ret = 1;
      last;
    }
  }
  close KIF;
  return $ret;
}

sub updatekif ($$) {
  # ³ÁÌÚ·Á¼°
  my ($url,$out) = @_;
  if ($url =~ /.kif$/) {
    system("curl", "-o", $out, $url);
    return resignedkif($out);
  }
  # ²¦°ÌÀïÍÑ javascript²òÀÏ
  my $tmpfile = "tmp";
  system("curl", "-o", $tmpfile, $url);
  open (TMP, "/usr/bin/nkf -e $tmpfile|") || die "open $!";
  open (OUT, "|/usr/bin/nkf -s >$out") || die "open $!";
  print OUT "# KIFU\n";
  my @file=("£°", "£±", "£²", "£³", "£´", "£µ", "£¶", "£·", "£¸", "£¹");
  my @rank=("Îí", "°ì", "Æó", "»°", "»Í", "¸Ş", "Ï»", "¼·", "È¬", "¶å");
  my @koma=("", "Êâ", "¤È", "¹á", "À®¹á", "·Ë", "À®·Ë",
	    "¶ä",		# 7
	    "À®¶ä",
	    "³Ñ", 		# 9
	    "ÇÏ",
	    "Èô",
	    "Îµ",
	    "¶â", # 13,
	    "À®¶â?",
	    "¶Ì");
  while (<TMP>) {
    next unless / *te\[[0-9]+\]= *([0-9]+); *co\[[0-9]+\]=[0-9]; *ki\[[0-9]+\]=([0-9]+); *fx\[[0-9]+\]=([0-9]+); *fy\[[0-9]+\]=([0-9]+); *tx\[[0-9]+\]=([0-9]); *ty\[[0-9]+\]=([0-9]); *na\[[0-9]+\]=([0-9]);/;
    my ($number, $ptype, $fromx, $fromy, $tox, $toy, $promote) = ($1, $2, $3, $4, $5, $6, $7);
    if ($fromx < 10) {
      printf(OUT "%4d %s%s%s(%d%d)\n", $number, $file[$tox], $rank[$toy],
	     $koma[$ptype].($promote?"À®" : ""), $fromx, $fromy);
    } else {
      printf(OUT "%4d %s%s%s\n", $number, $file[$tox], $rank[$toy], $koma[$ptype]."ÂÇ");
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
