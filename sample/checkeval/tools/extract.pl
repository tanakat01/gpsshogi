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
while (<>) {
    my $line = &parse($_);
    if ($line->{moves} == 40) {
	$line1 = undef;
	$line2 = undef;
    }

    if (defined $line2) {
	if (($line->{tsumero}->{result} == 0)
	    && ($line2->{tsumero}->{result} == 1)) {
	    show_property($line2->{tsumero}, &position($line2,1));
	    show_property($line->{tsumero}, &position($line,1));
	}
#	if (($line->{escape}->{result} == 0)
#	    && ($line2->{escape}->{result} == 1)) {
#	    show_property($line2->{escape}, &position($line2,0));
#	    show_property($line->{escape}, &position($line,0));
#	}
    }

    $line2 = $line1;
    $line1 = $line;
}
