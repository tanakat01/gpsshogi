#!/usr/bin/perl -w
use strict;
use Getopt::Std;

my %count;

my $options = {};
getopts('c:R', $options);
my $config_file = $options->{c} || "config";
my $run = $options->{R};
my $command = join(' ', @ARGV);
my $prevhost = "";
open (IN, $config_file) || die "open $! $config_file";
while (<IN>) {
  chomp;
  next if /^#/;
  s/#.*//;
  if (m|^(/usr/bin/)?ssh\s+([a-z0-9]+)\s+([^\s].*)|) {
    my $host=$2;
    print STDERR "ssh $host $command\n";
    system ("/usr/bin/ssh", "$host", $command)
	if ($run && $prevhost ne $host);
    $count{$host}++;
    $prevhost = $host;
  } elsif (/[^a-z]ssh[^a-z]/) {
    warn "unexpected ssh line $_";
  }
}
close IN;

foreach my $host (sort keys %count) {
    printf STDERR "count %12s %2d\n", $host, $count{$host};
}
