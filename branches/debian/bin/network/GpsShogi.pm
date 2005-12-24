package GpsShogi;
use strict;
use IPC::Open2;
use IO::Handle;
require("ctime.pl");

BEGIN { $| = 1; }

sub new ($) {
    my ($pkg, $command) = @_;

    my $this = { command => $command };
    print STDERR "SYSTEM:execute '$command'\n";
    $this->{pid} = open2($this->{reader}, $this->{writer}, $command);
    bless $this;
    return $this;
}

sub set_logger ($$) {
    my ($this, $logger) = @_;
    $this->{logger} = $logger;
    $this->{logger}->autoflush(1);
}

sub send ($$)
{
    my ($this, $message) = @_;
    my ($writer, $logger) = ($this->{writer}, $this->{logger});
    print $writer "$message";
    print STDERR "TGPS:$message",&ctime(time);
    print $logger "TGPS:$message",&ctime(time)
	if ($this->{logger});
}

sub read ($)
{
    my ($this) = @_;
    my ($reader, $logger) = ($this->{reader}, $this->{logger});
    my $line = <$reader>;
    if (defined $line) {
	print STDERR "FGPS:$line",&ctime(time);
	print $logger "FGPS:$line",&ctime(time)
	    if ($this->{logger});
    } else {
	warn "prog_read failed";
    }
    return $line;
}

# utility
sub make_time_string() {
    my ($sec,$min,$hour,$mday,$mon,$year,$wday,$yday,$isdst) = localtime(time);
    $year += 1900; $mon += 1;
    return "$year-$mon-$mday-$hour:$min:$sec";
}

sub make_record_filename($$) {
    my ($initial_filename, $opname) = @_;
    my $record_filename = $initial_filename;
    $record_filename =~ s/\.[^.]*//;
    $record_filename .= "-$opname.csa";
    return $record_filename;
}

# END
return 1;


