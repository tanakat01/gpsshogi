#!/usr/bin/perl -w -I./network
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
use CsaClient;

### TODO: select を使って，長考中にもサーバから来る通信を読み流す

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
#-- Program related
sub prog_start ($$$$)
{
    my ($sente, $csafilename, $opname, $timeleft) = @_;
    my $cmd = "./sente -csafilename '$csafilename'"
	." -opname x1_$opname"
	    ." -issente $sente -limit $limit -timeleft $timeleft"
		. " -nodelimit $nodelimit"
		    ." 2> logs/`date +%Y%m%d%H%M.log`";
    print STDERR "SYSTEM:execute '$cmd'\n";
    my $pid = open2 (\*PROG_RDR,\*PROG_WTR,$cmd);
    return $pid;
}

sub prog_start_new ($$$$)
{
    my ($sente, $csafilename, $opname, $timeleft) = @_;
    my $black = ( $sente ? "gps" : "x1_" . $opname);
    my $white = (!$sente ? "gps" : "x1_" . $opname);
    my $cmd = "./gpsshogi -c -o '$csafilename' -b $black -w $white "
	. ($sente ? "-s" : "") . " -l $limit -T $timeleft"
	    . " -n $nodelimit 2> logs/`date +%Y%m%d%H%M.log`";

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
    if (defined $line) {
	print STDERR "FGPS:$line";
	print LOGFILE "FGPS:$line";
    } else {
	warn "prog_read failed";
    }
    return $line;
}

#-- CSA protocol

sub csa_handle_message ($$)
{
    my $line = shift;
    my $client = shift;
    if ($line =~ /\#/) {
	do
	{
	    $line = $client->read_skip_chat();
	    if ($line =~ /^\#(WIN|LOSE|DRAW)/) {
		if ($line =~ /^\#WIN/) {
		    $client->chat_com("kachi-mashita");
		} elsif ($line =~ /^\#DRAW/) {
		    $client->chat_com("hikiwake-deshita");
		} else {
		    $client->chat_com("make-mashita");
		}
		return 1;
	    }
	} while ($line =~ /\#/);
	return 1;
    }
    return 0;
}
#--- Main routine
my $client = new CsaClient($user, $pass);
$client->connect($host, $port);
$client->login_x1();

while (1) {
    $client->offer_game_x1();
    my ($sente, $csafilename, $opname, $timeleft)
	= $client->wait_opponent($csafile_basename);
    $client->chat_com("yoroshiku-onegai-simasu > $opname-san");
    if ($sente == -1) {
	$client->logout();
	$client->disconnect();
	die "ERR: error in reading csa initial strings";
    }
    if ($sente == -2) {
	warn "rejected";
	next;
    }

    prog_start ($sente, $csafilename, $opname, $timeleft);

    if ($sente == 0) {
	my $line;
	# op turn
	$line = $client->read_skip_chat();
	last if (csa_handle_message ($line, $client));
	$line =~ s/,T(\d+)$//;
	prog_send ($line);
    }

    while (1) {
	# my turn
	my $line = prog_read;
	last
	    if (! defined $line);

	$client->send($line)
	    if (defined $line);	# %TORYOの時は undefined
	$line = $client->read_skip_chat();
	last if (csa_handle_message ($line, $client));

	# op turn
	$line = $client->read_skip_chat();
	last if (csa_handle_message ($line, $client));
	$line =~ s/,T(\d+)$//;
	prog_send ($line);
    }

    print "end game\n";
    last
	unless ($ENV{'LOOP'});
    sleep 10;			# cpu cool down
}

$client->logout();
$client->disconnect();
