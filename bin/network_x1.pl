#!/usr/bin/perl -w
#
#Some environments that this programs looks
#
#LIMIT 1600
#GAMENAME "testgps"
#ISSENTE, ISGOTE
#LOOP
#SHOGIUSER
#SHOGIPASS

use strict;
use IPC::Open2;
use Socket;
use IO::Handle;
use File::Basename;

#--- Global Variables
my $test = shift || 0;
my $host = "wdoor.c.u-tokyo.ac.jp";
#$host = "gserver.computer-shogi.org";
#$host = '192.168.0.1'; #for GPW2003 cup
#$host = 'localhost'; #for GPW2003 cup
my $port = '4081';
$port = $ENV{PORT}
    if $ENV{PORT};
my $user = $test ? 'teamgps' : 'testgps';
my $pass = $test ? 'os4QRTvls' : 'hogetaro';
$user = $ENV{SHOGIUSER}
    if ($ENV{SHOGIUSER});
$pass = $ENV{SHOGIPASS}
    if ($ENV{SHOGIPASS});
my $logfile_basename = "logs/network_";
my $csafile_basename = "csa/network_";
my $timeleft = 1500;
mkdir (dirname($logfile_basename));
mkdir (dirname($csafile_basename));

my $limit = ($ENV{LIMIT}
	     ? $ENV{LIMIT} : 1600);
my $nodelimit = ($ENV{NODELIMIT} ? $ENV{NODELIMIT} : 1600000);

my ($sec,$min,$hour,$mday,$mon,$year,$wday,$yday,$isdst) = localtime(time);
$year += 1900; $mon += 1;
my $logfilename = "$logfile_basename$year-$mon-$mday-$hour:$min:$sec.log";
open LOGFILE, "> $logfilename" || die "could not open $logfilename";
print LOGFILE "log start - $logfilename\n";

$| = 1;
#--- Subroutines
#-- for remote communication
sub remote_send ($$)
{
    my $sock = shift;
    my $message = shift;

    print $sock "$message";
    print STDERR "SEND:$message";
    print LOGFILE "SEND:$message";
}

sub remote_read ($)
{
    my $sock = shift;

    my $line = <$sock>;
    die "read from server failed! $!"
	unless defined $line;

    print STDERR "RECV:$line";
    print LOGFILE "RECV:$line";

    return $line;
}

sub remote_connect ($$)
{
    my $remote = shift;
    my $port = shift;
    print STDERR "SYSTEM:connect to $remote:$port\n";

    die "No port" unless $port;
    my $iaddr   = inet_aton($remote)               || die "no host: $remote";
    my $paddr   = sockaddr_in($port, $iaddr);

    my $proto   = getprotobyname('tcp');
    my $sock;

    socket($sock, PF_INET, SOCK_STREAM, $proto)  || die "socket: $!";
    connect($sock, $paddr)    || die "connect: $!";

    $sock->autoflush (1);

    print STDERR "SYSTEM:connected\n";

    sleep 1;

    remote_send $sock, "LOGIN $user $pass x1\n";

    my $line;
    do
    {
	$line = remote_read $sock;
    }
    while ($line !~ /LOGIN:$user/);

    die "ERR :$line" unless $line =~ /OK/;

    do
    {
	$line = remote_read $sock;
    }
    while ($line !~ /\#\#\[LOGIN\] \+OK x1/);

    die "ERR :$line" unless $line =~ /OK/;

    return $sock;
}

sub start_game ($)
{
    my ($sec,$min,$hour,$mday,$mon,$year) = localtime(time);
    $year += 1900; $mon += 1;
    print STDERR "SYSTEM:start_game $year-$mon-$mday $hour:$min\n";

    my $sock = shift;
    my $gamename = ($ENV{'GAMENAME'} 
		    ? $ENV{'GAMENAME'} : "testgps");

    if ($ENV{'ISSENTE'})
    {
	remote_send $sock, "%%GAME $gamename +\n";
    }
    elsif ($ENV{'ISGOTE'})
    {
	remote_send $sock, "%%GAME $gamename -\n";
    }
    else
    {
	#default SENTE
	remote_send $sock, "%%GAME $gamename +\n";
    }
}

sub remote_disconnect ($)
{
    my $sock = shift;
    remote_send $sock, "LOGOUT\n";

    my $line;
    while ($line = remote_read $sock)
    {
	print $line;
    }
}

#-- Program related
sub prog_start ($$$)
{
    my ($sente, $csafilename, $opname) = @_;
    my $cmd = "./sente -csafilename '$csafilename'"
	." -opname x1_$opname"
	    ." -issente $sente -limit $limit -timeleft $timeleft"
		. " -nodelimit $nodelimit"
		    ." 2> logs/`date +%Y%m%d%H%M.log`";
    print STDERR "SYSTEM:execute '$cmd'\n";
    my $pid = open2 (\*PROG_RDR,\*PROG_WTR,$cmd);
    return $pid;
}

sub prog_send ($)
{
    my $message = shift;

    print PROG_WTR "$message";
    print STDERR "TGPS:$message";
    print LOGFILE "TGPS:$message";
}

sub prog_read ()
{
    my $line = <PROG_RDR>;
    if (defined $line) 
    {
	print STDERR "FGPS:$line";
	print LOGFILE "FGPS:$line";
    }
    else
    {
	warn "prog_read failed";
    }
    return $line;
}

#-- CSA protocol
sub csa_get_sente ($)
{
    print STDERR "SYSTEM:get_sente\n";
    my $sock = shift;
    my $sente = -1;
    my $line;
    $timeleft = -1;
    my $sente_name = "unknown";
    my $gote_name  = "unknown";

    my ($sec,$min,$hour,$mday,$mon,$year,$wday,$yday,$isdst) = localtime(time);
    $year += 1900; $mon += 1;
    my $csafilename = "$csafile_basename$year-$mon-$mday-$hour:$min:$sec.log";

    while (1)
    {
	$line = remote_read $sock;
	next
	    if ($line =~ /^\#/); # ignore ##[CHAT]
	if ($line =~ /^Name\+:(.+)/)
	{
	    $sente_name = $1;
	}
	elsif ($line =~ /^Name\-:(.+)/)
	{
	    $gote_name = $1;
	}
	elsif ($line =~ /^Your_Turn:(?)/)
	{
	    $sente = 1 if $line =~ /\+/;
	    $sente = 0 if $line =~ /\-/;
	    print STDERR "SYSTEM: we are $sente\n";
	}
	elsif ($line =~ /^Total_Time:(.+)/)
	{
	    #we assume that Time_Unit is 1sec
	    $timeleft = $1;
	}
	elsif ($line =~ /^BEGIN Position/)
	{
	    $line = remote_read $sock;

	    print STDERR "SYSTEM:$line";
	    open CSAFILE, "> $csafilename";
	    while (1)
	    {
		$line = remote_read $sock;
		last if ($line =~ /^END Position/);
		print CSAFILE $line unless $line =~ /P[\+|\-]/;
	    }
	    close CSAFILE;
	}
	last
	    if ($line =~ /^END Game_Summary/);
    }

    remote_send $sock, "AGREE\n";
    $line = remote_read $sock;
    $sente = -2
	if ($line =~ /^REJECT/);

    return ($sente, $csafilename, ($sente ? $gote_name : $sente_name));
}

sub csa_handle_message ($$)
{
    my $line = shift;
    my $sock = shift;
    if ($line =~ /\#/)
	{
	    do
	    {
		$line = remote_read $sock;
		return 1 if ($line =~ /^\#(WIN|LOSE)/);
	    }
	    while ($line =~ /\#/);
	    return 1;
	}
    return 0;
}
#--- Main routine
my $sock = remote_connect ($host, $port);

while (1)
{
    start_game ($sock);
    my ($sente, $csafilename, $opname) = csa_get_sente ($sock);

    if ($sente == -1)
    {
	remote_disconnect ($sock);
	die "ERR: error in reading csa initial strings";
    }
    if ($sente == -2)
    {
	warn "rejected";
	next;
    }

    prog_start ($sente, $csafilename, $opname);

    if ($sente == 0)
    {
	my $line;
	# op turn
	do
	{
	    $line = remote_read ($sock);
	}
	while ($line =~ /^\#\#/);
	last if (csa_handle_message ($line, $sock));
	$line =~ s/,T(\d+)$//;
	prog_send ($line);
    }

    while (1)
    {
	# my turn
	my $line = prog_read;
	remote_send ($sock, $line)
	    if (defined $line);	# %TORYO¤Î»þ¤Ï undefined
	do
	{
	    $line = remote_read ($sock);
	}
	while ($line =~ /^\#\#/);

	last if (csa_handle_message ($line, $sock));

	# op turn
	do
	{
	    $line = remote_read ($sock);
	}
	while ($line =~ /^\#\#/);
	last if (csa_handle_message ($line, $sock));
	$line =~ s/,T(\d+)$//;
	prog_send ($line);
    }

    print "end game\n";
    last 
	unless ($ENV{'LOOP'});
    sleep 10;			# cpu cool down
}

remote_disconnect ($sock);
