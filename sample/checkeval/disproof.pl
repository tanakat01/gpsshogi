#!/usr/bin/perl -w
use strict;
use Getopt::Std;
use IO::File;
use CheckEval;

my %options;
getopts('x:y:X:Y:N:', \%options);

my $pdp_filename = $options{'y'};
my $property_filename = $options{'x'};
my $max_id = 240000;
$max_id = $options{'N'}
    if $options{'N'};
my $x_out = "disproof-x.txt";
$x_out = $options{'X'}
    if $options{'X'};
my $y_out = "disproof-y.txt";
$y_out = $options{'Y'}
    if $options{'Y'};
my $dir = `dirname $y_out`;
chop $dir;
my $logy_out = ($dir ne "."
  ? $dir."/log-".(`basename $y_out`)
  : "log-$y_out");
#print STDERR "$logy_out\n";

die "pleas specify pdp_filename and property_filename"
    unless $pdp_filename && $property_filename;

open (PDP, "$pdp_filename")
    || die $!;
open (X, "> $x_out")
    || die $!;
open (Y, "> $y_out")
    || die $!;
open (LOGY, "> $logy_out")
    || die $!;

my $prop_io = new IO::File("< $property_filename")
    || die $!;

sub print_x ($$) {
    my ($record_id, $state_id) = @_;
    my @properties = CheckEval::getProperties($prop_io, $record_id, $state_id);
    my $blackStand = &CheckEval::makeBlackStand(@_);
    print X "$blackStand\n";
}


while (<PDP>) {
    my ($record_id, $state_id, $defense_p, $defense_d,
	$attack_p, $attack_d, $tsumero_p, $tsumero_d) = split(/\s+/);
    next
	unless ($state_id % 2==1); # 後手を詰められなかった局面だけ使う (先手番)
    last
	if ($record_id >= $max_id);
    if ($attack_d > 1) {
	#print STDERR "$record_id, $state_id\n";
	print Y "$attack_d\n";
	print LOGY log($attack_d)/log(2)."\n";
	&print_x($record_id, $state_id);
    }
}

