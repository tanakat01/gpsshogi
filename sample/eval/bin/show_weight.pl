#!/usr/bin/perl -w
use strict;
while (<>) {
    chomp;
    next
	if (/^%/ || /[0-9] [0-9]/);
    printf '%8.2f'."\n", $_*100;
}
