#!/usr/bin/perl -w
use strict;
use FileHandle;

my %finished;
my %playing;

my $ire = '[A-Za-z0-9_@-]+';

my $finished_fh = new FileHandle "> finished.txt" || die "open $!";
$finished_fh->autoflush(1);

sub get_record_info ($)
{
    my ($record) = @_;
    $record->{moves} = 0;
    $record->{result} = 'unknown';
    $record->{time} = [0,0];
    my $turn = 0;
    open CSA, $record->{file}
	|| die "$!";
    while (<CSA>) {
	chomp;
	if (/^[+-][0-9][0-9][0-9][0-9]/) {
	    ++$record->{moves};
	    next;
	}
	if (/^T([0-9]+)/) {
	    $record->{time}[$turn] += $1;
	    $turn = ($turn+1)%2;
	    next;
	}
	if (/^\'\$END_TIME:(.*)/) {
	    $record->{endtime} = $1;
	    next;
	}
	if (/^\'summary:([^:]+):([^:]+):([^:]+)/) {
	    $record->{summary} = $_;
	    $record->{reason} = $1;
	    $record->{win} = $3;
	    $record->{lose} = $2;
	    if ($record->{lose} =~ /win$/) {
		my $tmp = $record->{win};
		$record->{win} = $record->{lose};
		$record->{lose} = $tmp;
	    }
	    next
		if ($record->{reason} =~ /abnormal/
		   || $record->{reason} =~ /time up/);
	    if ($record->{win} =~ /win$/) {
		if ($record->{win} =~ /^$record->{sente} win$/) {
		    $record->{result} = 'sente';
		} elsif ($record->{win} =~ /^$record->{gote} win$/) {
		    $record->{result} = 'gote';
		}
	    } elsif ($record->{win} =~ /draw/) {
		$record->{result} = 'draw';
	    }
	    next;
	}
    }
    return $record;
}

sub add_record_finished ($$) {
    my ($fh, $record) = @_;
    printf $fh "%s %s %s %d %d %d %s %s\n",
	$record->{file}, $record->{sente}, $record->{gote},
	    $record->{moves}, $record->{time}[0], $record->{time}[1],
		$record->{result},
	    $record->{reason}
}
sub add_record ($$) {
    my ($fh, $record) = @_;
    printf $fh "%s %s %s %d %d %d\n",
	$record->{file}, $record->{sente}, $record->{gote},
	    $record->{moves}, $record->{time}[0], $record->{time}[1];
}

sub update ($) {
    %playing = ();
    my ($dir) = @_;
    opendir DIR, $dir || die "opendir $dir !";
    while (my $file=readdir(DIR)) {
	next
	    if $file =~ /^\./;
	next
	    unless $file =~ /^($ire)\+($ire\-[0-9]+-[0-9]+)[\+:]($ire)[\+:]($ire)[\+:]([0-9]{4})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})\.csa$/;
	my $record = { event => $1, game => $2, sente => $3, gote => $4,
		       year => $5, month => $6, date => $7, hour => $8,
		       minute => $9, second => $10, file => "$file"
		     };
	next
	    if ($finished{$file});
	get_record_info($record);
	if ($record->{endtime}) {
	    print STDERR "$file\n";
	    $finished{$file} = 1;
	    add_record_finished($finished_fh, $record);
	} else {
	    $playing{$file} = $record;
	}
    }
    closedir DIR;
    my $playing_fh = new FileHandle "> playing.txt" || die "open $!";
    foreach my $file (keys %playing) {
	my $record = $playing{$file};
	add_record($playing_fh, $record);
    }
    close $playing_fh;
}

my $dir = $ARGV[0];
while (1) {
    update($dir);
    sleep 5;
}
