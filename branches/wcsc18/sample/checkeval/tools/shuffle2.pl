#!/usr/bin/perl -w
# 二つのファイル x, y の行をシャッフル
use strict;

sub swap ($$$) {
    my ($array, $i, $j) = @_;
    my $tmp = $array->[$i];
    $array->[$i] = $array->[$j];
    $array->[$j] = $tmp;
}

my $xfile = $ARGV[0];
my $yfile = $ARGV[1];
open X, "$xfile.txt"
    || die "open $!";
my $x = ();
@$x = <X>;
close X;
open Y, "$yfile.txt"
    || die "open $!";
my $y = ();
@$y = <Y>;
close Y;

my $reserve = ($ARGV[2] ? $ARGV[2] : 1024);
my $size = 0 + @$x;
foreach my $i (0 .. $reserve-1)
{
    my $shuffle = rand($size);
    swap($x, $i, $shuffle);
    swap($y, $i, $shuffle);
}

open XV, "> $xfile-v.txt"
    || die "open $!";
open YV, "> $yfile-v.txt"
    || die "open $!";
foreach my $i (0 .. $reserve -1){
    print XV $x->[$i];
    print YV $y->[$i];
}
close XV;
close YV;

open XL, "> $xfile-l.txt"
    || die "open $!";
open YL, "> $yfile-l.txt"
    || die "open $!";
foreach my $i ($reserve .. $size-1){
    print XL $x->[$i];
    print YL $y->[$i];
}
close XL;
close YL;

