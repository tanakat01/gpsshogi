#!/usr/bin/perl -w
use strict;
sub value($) {
  my ($line) = @_;
  my ($name, $a0, $v0, $a1, $v1, $p) = split(/\s+/,$line);
  return abs($a1) + $v1;
}

my @lines = <>;

print sort { value($b) <=> value($a) }  @lines;;
