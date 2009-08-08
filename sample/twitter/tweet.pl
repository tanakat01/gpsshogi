#!/usr/bin/perl -w
use strict;
use Getopt::Std;
use NKF;
use URI::Escape;
my %options;
getopts('t:TS:u:', \%options);

# ./tweet.pl [-et:TS:] files

my $name = "gpsshogi";
my $name_en = "gpsshogi_en";
open(PASS, "passwd") || die "open $!";
my $pass = <PASS>;
close PASS;
my $dryrun=  ! defined $options{T};
my $url = $options{u};
my $seconds = $options{S};
my $titlefile = $options{t};

my $twitter_com = "twitter.com"; # "128.121.146.228";

sub say ($) {
  my ($content) = @_;
  print STDERR "\nSEND $name:$content\n\n";
  my $ret = system("curl", "-v", "-u", "$name:$pass", "-d", "status=$content", "http://$twitter_com/statuses/update.json")
    unless $dryrun;
  print STDERR "result $ret\n";
  sleep 1;
}
sub say_en ($) {
  my ($original) = @_;
  my $content = uri_escape($original);
  print STDERR "\nSEND $name_en:$content ($original)\n\n";
  system("curl", "-A", "test", "-v", "-u", "$name_en:$pass", "-d", "status=$content", "http://$twitter_com/statuses/update.json")
    unless $dryrun;
  sleep 1;
}

sub announce_title ($$$$) {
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

if ($titlefile && $url && $seconds) {
  open (TITLE, $titlefile) || die "open $!";
  my @title = <TITLE>;
  close TITLE;
  &announce_title(join("",@title), $url, $seconds, 1);
}


foreach my $file (@ARGV) {
  open (IN, $file) || die "open $!";
  my @contents = <IN>;
  close IN;
  if ($file =~ /-en.txt/) {
    say_en(join("", @contents));
  }
  else {
    say(join("", @contents));
  }
}
