#!/usr/bin/perl -w
# ファイルの行をシャッフル
use strict;

sub swap ($$$) {
    my ($array, $i, $j) = @_;
    my $tmp = $array->[$i];
    $array->[$i] = $array->[$j];
    $array->[$j] = $tmp;
}

my $xfile = $ARGV[0];
open X, "$xfile.txt"
    || die "open $!";
my $x = ();
@$x = <X>;
close X;

my $reserve = ($ARGV[1] ? $ARGV[1] : 1024);
my $size = 0 + @$x;
foreach my $i (0 .. $reserve-1)
{
    my $shuffle = rand($size);
    swap($x, $i, $shuffle);
}

open XV, "> $xfile-v.txt"
    || die "open $!";
foreach my $i (0 .. $reserve -1){
    print XV $x->[$i];
}
close XV;

open XL, "> $xfile-l.txt"
    || die "open $!";
foreach my $i ($reserve .. $size-1){
    print XL $x->[$i];
}
close XL;

