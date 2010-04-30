#!/usr/bin/perl -w
use strict;
use Getopt::Std;

# sync.pl -l localdir -h host -r remotedir
# -- localdir/in -> remotedir@host/in
# -- remotedir@host/out -> remotedir@host/out

my %options;
getopts("l:h:r:",\%options);

my ($localdir, $host, $remotedir)
  = ($option{l} || ".",
     $option{h} || "gps.tanaka.ecc.u-tokyo.ac.jp",
     $option{r} || "");

open (filetostdout.pl -k -d /dir | ssh komaba stdintofile.pl -d /dir
