#!/usr/bin/perl -w
use strict;

sub parse ($) {
    my ($line) = @_;
    my $result = {};

    my ($id, $moves, $e_p, $e_d, $s_p, $s_d, $t_p, $t_d) 
	= split(/\s+/,$line);
    $result->{id} = $id;
    $result->{moves} = $moves;
    $result->{escape} = { proof  => $e_p, disproof => $e_d };
    $result->{sokudumi} = { proof  => $s_p, disproof => $s_d };
    $result->{tsumero} = { proof  => $t_p, disproof => $t_d };
    return $result;
}

sub show_property ($@) {
    my ($property,$id,$moves) = @_;
    print "$id $moves $property->{proof} $property->{disproof}\n";
}

sub position ($$) {
    my ($line,$negative) = @_;
    return ($line->{id}, -$line->{moves})
	if ($negative);
    return ($line->{id}, $line->{moves});
}

my $tsumero_instances = {};

sub output() {
    foreach my $tsumero (keys %$tsumero_instances) {
	my $line = $tsumero_instances->{$tsumero};
	show_property($line->{tsumero}, &position($line,1));
    }
    $tsumero_instances = {};
}

sub good_property ($) {
    my ($property) = @_;
    return ($property->{proof} > 0);
}
sub property_key ($$) {
    my ($moves,$property) = @_;
    return "" . $moves % 2 . "-"
	. $property->{proof} . "-" . $property->{disproof};
}

my $last_move = undef;
while (<>) {
    my $line = &parse($_);
    if (defined($last_move) && ($line->{moves} < $last_move)) {
	output();
    }
    $last_move = $line->{moves};

    if (&good_property($line->{tsumero})) {
	my $key = &property_key($line->{moves}, $line->{tsumero});
	$tsumero_instances->{$key} = $line; # overwrite
    }
}
output();
