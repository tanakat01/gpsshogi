package GpsShogi;
use strict;
use IPC::Open2;
use IO::Handle;
require("ctime.pl");

BEGIN { $| = 1; }

sub make_command ($) {
    my ($config) = @_;
    my $options = { initial_filename => '-f',
		    black => '-b', white => '-w',
		    limit => '-l', table_size => '-t',
		    table_record_limit => '-L',
		    node_limit => '-n',
		    timeleft => '-T', byoyomi => '-B',
		    record_filename => '-o',
		  };
    $config->{record_filename}
	= make_record_filename($config->{initial_filename},
			       $config->{black}, $config->{white});
    my $command = "./gpsshogi -v -c -e progress " . $config->{other_options};
    $command .= " -s"
	if ($config->{sente});
    foreach my $key (keys %$config) {
	next
	    unless (defined($options->{$key}));
	$command .= " " . $options->{$key} . " " . $config->{$key};
    }
    my $time_string = make_time_string();
    my $logfile = sprintf('%s%s-%s-%s.log', $config->{logfile_basename},
			  $time_string, $config->{black}, $config->{white});
    $command .= " 2> $logfile";
    return $command;
}

sub new ($@) {
    my ($pkg, $config) = @_;
    my $this = { config => $config };

    my $command = make_command($config);
    $this->{command} = $command;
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
    return sprintf('%04d%02d%02d-%02d:%02d:%02d',
		   $year,$mon,$mday,$hour,$min,$sec);
}

sub make_record_filename($$$) {
    my ($initial_filename, $black, $white) = @_;
    my $record_filename = $initial_filename;
    $record_filename =~ s/\.[^.]*//;
    $record_filename .= "-$black-$white.csa";
    return $record_filename;
}

# END
return 1;
