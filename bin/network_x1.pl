#!/usr/bin/perl -w -I.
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
use IO::Handle;
use File::Basename;
use network::CsaClient;
use network::GpsShogi;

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
my $log_handle;
open $log_handle, "> $logfilename" || die "could not open $logfilename";
print $log_handle "log start - $logfilename\n";

$| = 1;
#--- Subroutines
sub make_command ($$$$)
{
    my ($sente, $csafilename, $opname, $timeleft) = @_;
    my $cmd = "./sente -csafilename '$csafilename'"
	." -opname x1_$opname"
	    ." -issente $sente -limit $limit -timeleft $timeleft"
		. " -nodelimit $nodelimit"
		    ." 2> logs/`date +%Y%m%d%H%M.log`";
    return $cmd;
}

sub make_command_new ($$$$)
{
    my ($sente, $csafilename, $opname, $timeleft) = @_;
    my $black = ( $sente ? "gps" : "x1_" . $opname);
    my $white = (!$sente ? "gps" : "x1_" . $opname);
    my $cmd = "./gpsshogi -c -f '$csafilename' -b $black -w $white "
	. ($sente ? "-s" : "") . " -l $limit -T $timeleft"
	    . " -n $nodelimit 2> logs/`date +%Y%m%d%H%M.log`";
    return $cmd;
}

#--- Main routine
my $client = new CsaClient($user, $pass);
$client->connect($host, $port);
$client->login_x1();

my $gamename = ($ENV{'GAMENAME'} ? $ENV{'GAMENAME'} : "testgps");
my $sente_string = "*"; # dont care
if ($ENV{'ISSENTE'}) {
    $sente_string = "+";
}
elsif ($ENV{'ISGOTE'}) {
    $sente_string = "-";
}

while (1) {
    $client->offer_game_x1($gamename, $sente_string);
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

    my $command = make_command_new($sente, $csafilename, $opname, $timeleft);
    my $program = new GpsShogi($command);
    $program->set_logger($log_handle);

    $client->play($program);

    print STDERR "end game\n";
    last
	unless ($ENV{'LOOP'});
    sleep 10;			# cpu cool down
}

$client->logout();
$client->disconnect();
