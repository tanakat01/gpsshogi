#!/usr/bin/perl -w
use strict;
use Getopt::Std;

my %options;
getopt('x:y:X:Y:N:', \%options);

my $pdp_filename = $options{'y'};
my $property_filename = $options{'x'};
my $max_id = 240000;
$max_id = $options{'N'}
    if $options{'N'};
my $x_out = "tsumero-x.txt";
$x_out = $options{'X'}
    if $options{'X'};
my $y_out = "tsumero-y.txt";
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
open (PROP, "$property_filename")
    || die $!;
open (X, "> $x_out")
    || die $!;
open (Y, "> $y_out")
    || die $!;
open (LOGY, "> $logy_out")
    || die $!;

sub print_x ($$) {
    my ($target_record_id, $target_state_id) = @_;
    while (my $line = <PROP>) {
	my ($record_id, $state_id, @properties) = split(/\s+/, $line);
	next
	    unless ($record_id == $target_record_id)
		&& ($state_id == $target_state_id);
	foreach my $i (0..6) {
	    print X "$properties[$i] ";
	}
	print X "\n";
	return;
    }
    die "oops";
}


while (<PDP>) {
    my ($record_id, $state_id, $defense_p, $defense_d,
	$attack_p, $attack_d, $tsumero_p, $tsumero_d) = split(/\s+/);
    next
	unless ($state_id % 2==0); # 後手に詰めろがかかった局面だけ使う (後手番)
    last
	if ($record_id >= $max_id);
    if ($tsumero_p > 0) {
	#print STDERR "$record_id, $state_id\n";
	print Y "$tsumero_p\n";
	print LOGY log($tsumero_p)/log(2)."\n";
	&print_x($record_id, $state_id);
    }
}

