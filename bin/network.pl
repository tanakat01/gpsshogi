#!/usr/bin/perl -w
use IPC::Open2;
use Socket;
use IO::Handle;
use File::Basename;

#--- Global Variables
$test = shift || 0;
$host = "wdoor.c.u-tokyo.ac.jp";
#$host = "gserver.computer-shogi.org";
#$host = '192.168.0.1'; #for GPW2003 cup
#$host = 'localhost'; #for GPW2003 cup
$port = '4081';
$user = $test ? 'teamgps' : 'testgps';
$pass = $test ? 'os4QRTvls' : 'hogetaro';
$logfile_basename = "logs/network_";
$csafile_basename = "csa/network_";
mkdir (dirname($logfile_basename));
mkdir (dirname($csafile_basename));

$timeleft = 1500;
$timeleft = $ENV{TIMELEFT}
    if ($ENV{TIMELEFT});
$limit = 1600;
$limit = $ENV{LIMIT}
    if ($ENV{LIMIT});

my ($sec,$min,$hour,$mday,$mon,$year,$wday,$yday,$isdst) = localtime(time);
$year += 1900;
$logfilename = "$logfile_basename$year-$mon-$mday-$hour:$min:$sec.log";
$csafilename = "$csafile_basename$year-$mon-$mday-$hour:$min:$sec.log";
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

    $line = <$sock>;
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

    remote_send $sock, "LOGIN $user $pass\n";

    do
    {
	$line = remote_read $sock;
    }
    while (!$line =~ /LOGIN:$user/);

    die "ERR :$line" unless $line =~ /OK/;

    return $sock;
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
sub prog_start ($)
{
    my $sente = shift;
    my $cmd="./sente -csafilename '$csafilename' -issente $sente -limit $limit $timeleft $timeleft 2> logs/`date +%Y%m%d%H%M.log`";
    print STDERR "SYSTEM:execute '$cmd'\n";
    $pid = open2 (\*PROG_RDR,\*PROG_WTR,$cmd);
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

    print STDERR "FGPS:$line";
    print LOGFILE "FGPS:$line";

    return $line;
}

#-- CSA protocol
sub csa_get_sente ($)
{
    print STDERR "SYSTEM:get_sente\n";
    my $sock = shift;
    my $sente = -1;
    my $line;

    do
    {
	$line = remote_read $sock;

	if ($line =~ /Your_Turn:(?)/)
	{
	    $sente = 1 if $line =~ /\+/;
	    $sente = 0 if $line =~ /\-/;
	    print STDERR "SYSTEM: we are $sente\n";
	}
	elsif ($line =~ /BEGIN Position/)
	{
	    $line = remote_read $sock;

	    print STDERR "SYSTEM:$line";
	    open CSAFILE, "> $csafilename";
	    while (1)
	    {
		$line = remote_read $sock;
		last if ($line =~ /END Position/);
		print CSAFILE $line unless $line =~ /P[\+|\-]/;
	    }
	    close CSAFILE;
	}
    }
    while (! ($line =~ /END Game_Summary/));

    remote_send $sock, "AGREE\n";
    $line = remote_read $sock;

    return $sente;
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
	    }
	    while ($line =~ /\#/);
	    return 1;
	}
    return 0;
}
#--- Main routine
$sock = remote_connect ($host, $port);
$sente = csa_get_sente ($sock);

if ($sente == -1)
{
    remote_disconnect ($sock);
    die "ERR: are we sente or not?";
}

prog_start ($sente);

if ($sente == 0)
{
    # op turn
    $line = remote_read ($sock);
    last if (csa_handle_message ($line, $sock));
    $line =~ s/,T(\d+)$//;
    prog_send ($line);
}

while (1)
{
    # my turn
    $line = prog_read;
    remote_send ($sock, $line);
    $line = remote_read ($sock);
    last if (csa_handle_message ($line, $sock));

    # op turn
    $line = remote_read ($sock);
    last if (csa_handle_message ($line, $sock));
    $line =~ s/,T(\d+)$//;
    prog_send ($line);
}

remote_disconnect ($sock);

print "end game\n";
