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
}

sub send ($$)
{
    my ($this, $message) = @_;
    my ($writer, $logger) = ($this->{writer}, $this->{logger});
    print $writer "$message";
    print STDERR "TGPS:$message",&ctime(time);
    print $logger "TGPS:$message"
	if ($this->{logger});
}

sub read ($)
{
    my ($this) = @_;
    my ($reader, $logger) = ($this->{reader}, $this->{logger});
    my $line = <$reader>;
    if (defined $line) {
	print STDERR "FGPS:$line",&ctime(time);
	print $logger "FGPS:$line"
	    if ($this->{logger});
    } else {
	warn "prog_read failed";
    }
    return $line;
}

# END
return 1;


