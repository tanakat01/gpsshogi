#!/usr/bin/perl -w
use strict;
use Getopt::Std;
use IO::File;
use CheckEval;

my %options;
getopts('e:x:y:X:Y:N:', \%options);


my $pdp_filename = $options{'y'};
my $property_filename = $options{'x'};
my $everyN = 1;
$everyN = $options{'e'}
    if $options{'e'};
my $max_id = 240000;
$max_id = $options{'N'}
    if $options{'N'};
my $xbase = "x";
$xbase = $options{'X'}
    if $options{'X'};
my $ybase = "y";
$xbase = $options{'Y'}
    if $options{'Y'};

my $x_out = "disproof-$xbase.txt";
my $xS_out = "disproof-$xbase-S.txt";
my $xSe_out = "disproof-$xbase-Se.txt";
my $xSek_out = "disproof-$xbase-Sek.txt";
my $xSekc_out = "disproof-$xbase-Sekc.txt";
my $y_out = "disproof-$ybase.txt";
my $logy_out = "disproof-$ybase-log.txt";

die "pleas specify pdp_filename and property_filename"
    unless $pdp_filename && $property_filename;

open (PDP, "$pdp_filename")
    || die $!;
open (X, "> $x_out")
    || die $!;
open (XS, "> $xS_out")
    || die $!;
open (XSE, "> $xSe_out")
    || die $!;
open (XSEK, "> $xSek_out")
    || die $!;
open (XSEKC, "> $xSekc_out")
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
    my $blackStand = &CheckEval::makeBlackStand(@properties);
    my $blackBinaryStand = &CheckEval::makeBinaryBlackStand(@properties);
    my $whiteCastleEffect = &CheckEval::makeWhiteCastleEffect(@properties);
    my $whiteKingPos = &CheckEval::makeWhiteKingPosition(@properties);
    my $whiteCastle = &CheckEval::makeWhiteCastle(@properties);
    print X "$blackStand\n";
    print XS "$blackBinaryStand $blackStand\n";
    print XSE "$blackBinaryStand $blackStand $whiteCastleEffect\n";
    print XSEK "$blackBinaryStand $blackStand $whiteCastleEffect".
	" $whiteKingPos\n";
    print XSEKC "$blackBinaryStand $blackStand $whiteCastleEffect".
	" $whiteKingPos $whiteCastle\n";
}


my $numInstances = 0;
while (<PDP>) {
    my ($record_id, $state_id, $defense_p, $defense_d,
	$attack_p, $attack_d, $tsumero_p, $tsumero_d) = split(/\s+/);
    next
	unless ($state_id % 2==1); # 後手を詰められなかった局面だけ使う (先手番)
    last
	if ($record_id >= $max_id);
    next
	if (++$numInstances % $everyN);
    if ($attack_d > 1) {
	#print STDERR "$record_id, $state_id\n";
	print Y "$attack_d\n";
	print LOGY log($attack_d)/log(2)."\n";
	&print_x($record_id, $state_id);
    }
}

