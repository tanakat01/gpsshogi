#!/usr/bin/perl
use IPC::Open2;
use Socket;
use IO::Handle;

#--- Global Variables
$host = "gserver.computer-shogi.org";
#$host = '192.168.0.1'; #for GPW2003 cup
#$host = 'localhost'; #for GPW2003 cup
$port = '4081';
$user = 'teamgps';
$pass = 'os4QRTvls';
$logfile_basename = "logs/network_";
$csafile_basename = "csa/network_";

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

    print $sock "$message\n";
    print STDERR "SEND:$message\n";
    print LOGFILE "SEND:$message\n";
}

sub remote_read ($)
{
    my $sock = shift;

    my $line = <$sock>;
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
    $sock->autoflush;

    print STDERR "SYSTEM:connected\n";

    sleep 1;

    remote_send $sock, "LOGIN $user $pass";

    do
    {
	$line = remote_read $sock;
	print "RECV:$line";
    }
    while (!$line =~ /LOGIN:$user/);

    die "ERR :$line" unless $line =~ /OK/;

    return $sock;
}

sub remote_disconnect ($)
{
    $sock = shift;
    remote_send $sock, "LOGOUT";

    $line = remote_read $sock;
    die "ERR :$line" unless $line =~ /LOGOUT:completed/;
}

#-- CSA protocol
sub get_sente ($)
{
    print STDERR "SYSTEM:get_sente\n";
    my $sock = shift;
    my $sente = -1;

    do
    {
	my $line = remote_read $sock;
	if ($line =~ /Your_Turn:(?)/)
	{
	    $sente = 1 if $1 eq '+';
	    $sente = 0 if $1 eq '+';
	}
	elsif ($line =~ /BEGIN Position/)
	{
	    $line = remote_read $sock;
	    $line =~ /Jishogi_Declaration/ || return -1;

	    open CSAFILE, "> $csafilename" || return -1;
	    while (1)
	    {
		$line = remote_read $sock;
		break if ($line =~ /END Position/);
		print CSAFILE $line;
	    }
	    close CSAFILE;
	}
    }
    while (!$line =~ /END Game_Summary/);
    return $sente;
}
#--
sub start_prog ($)
{
    $sente = shift;
    $cmd="./sente -issente $sente -limit 1600 2> logs/`date +%Y%m%d%H%M.log`";
    print STDERR "SYSTEM:execute `$cmd`";
    $pid = open2(\*RDR,\*WTR,$cmd);
}

$sock = remote_connect ($host, $port);
$sente = get_sente (sock);

if ($sente == -1)
{
    remote_disconnect ($sock);
    die "ERR: are we sente or not?";
}
remote_disconnect ($sock);

print "end game\n";
