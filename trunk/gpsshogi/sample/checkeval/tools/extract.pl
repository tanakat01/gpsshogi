#!/usr/bin/perl -w
use strict;

sub parse ($) {
    my ($line) = @_;
    my $result = {};

    my ($id, $moves, $e_result, $e_tree, $e_p, $e_d,
	$s_result, $s_tree, $s_p, $s_d,
	$t_result, $t_tree, $t_p, $t_d) = split(/\s+/,$line);
    $result->{id} = $id;
    $result->{moves} = $moves;
    $result->{escape} = { result => $e_result,
			  tree   => $e_tree,
			  proof  => $e_p, disproof => $e_d
			};
    $result->{sokudumi} = { result => $s_result,
			    tree   => $s_tree,
			    proof  => $s_p, disproof => $s_d
			  };
    $result->{tsumero} = { result => $t_result,
			   tree   => $t_tree,
			   proof  => $t_p, disproof => $t_d
			 };
    return $result;
}

sub show_property ($@) {
    my ($property,$id,$moves) = @_;
    print "$id $moves $property->{result} $property->{tree} $property->{proof} $property->{disproof}\n";
}

sub position ($$) {
    my ($line,$negative) = @_;
    return ($line->{id}, -$line->{moves})
	if ($negative);
    return ($line->{id}, $line->{moves});
}

my ($line1, $line2) = (undef, undef);

my $tsumero_proof;
my $tsumero_disproof;

sub output() {
    my $count = 0;
    foreach my $proof (keys %$tsumero_proof) {
	my $line = $tsumero_proof->{$proof};
	show_property($line->{tsumero}, &position($line,1));
	++$count;
    }
    my $width = 2;
    my %written;
    while ($count) {
	foreach my $start (keys %$tsumero_proof) {
	    my $index = $start - $width;
	    if ((! $written{$index}) && $tsumero_disproof->{$index}) {
		show_property($tsumero_disproof->{$index}->{tsumero},
			      &position($tsumero_disproof->{$index},1));
		$written{$index} = 1;
		last
		    if (--$count <= 0);
	    }
	    $index = $start + $width;
	    if ((! $written{$index}) && $tsumero_disproof->{$index}) {
		show_property($tsumero_disproof->{$index}->{tsumero},
			      &position($tsumero_disproof->{$index},1));
		$written{$index} = 1;
		last
		    if (--$count <= 0);
	    }
	}
	$width += 2;
	last
	    if ($width > 20);
    }
    $tsumero_proof = {};
    $tsumero_disproof = {};
}


while (<>) {
    my $line = &parse($_);
    if ($line->{moves} == 40) {
	output();
    }
    if ($line->{tsumero}->{result} == 0) {
	$tsumero_proof->{$line->{moves}} = $line;
    } elsif ($line->{tsumero}->{result} == 1) {
	$tsumero_disproof->{$line->{moves}} = $line;
    }
}
output();
