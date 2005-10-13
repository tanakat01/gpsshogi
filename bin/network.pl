#!/usr/bin/perl -w
use strict;
use IO::Handle;
use File::Basename;
use network::CsaClient;
use network::GpsShogi;

#--- Global Variables
my $test = shift || 0;
my $host = "wdoor.c.u-tokyo.ac.jp";
$host = $ENV{SERVER}
    if ($ENV{SERVER});
my $port = '4081';
my $user = $test ? 'teamgps' : 'testgps';
my $pass = $test ? 'os4QRTvls' : 'hogetaro';
$user = $ENV{SHOGIUSER}
    if ($ENV{SHOGIUSER});
$pass = $ENV{SHOGIPASS}
    if ($ENV{SHOGIPASS});
my $limit = ($ENV{LIMIT}
	     ? $ENV{LIMIT} : 1600);
my $nodelimit = ($ENV{NODELIMIT} ? $ENV{NODELIMIT} : 1600000);
my $table_size = 10000000;	# for 6GB
$table_size = $ENV{TABLE_SIZE}
    if ($ENV{TABLE_SIZE});
my $table_record_limit = -5;	# for 6GB
$table_record_limit = $ENV{TABLE_RECORD_LIMIT}
    if ($ENV{TABLE_RECORD_LIMIT});
my $challenge_needed = 0;
$challenge_needed = 1
    if ($ENV{CHALLENGE});

my $logfile_basename = "logs/network_";
my $csafile_basename = "csa/network_";
mkdir (dirname($logfile_basename));
mkdir (dirname($csafile_basename));

my ($sec,$min,$hour,$mday,$mon,$year,$wday,$yday,$isdst) = localtime(time);
$year += 1900; $mon += 1;
my $logfilename = "$logfile_basename$year-$mon-$mday-$hour:$min:$sec.log";
my $log_handle;
open $log_handle, "> $logfilename" || die "could not open $logfilename";
print $log_handle "log start - $logfilename\n";

$| = 1;
#--- Subroutines
sub make_command ($$$$$)
{
    my ($sente, $csafilename, $opname, $timeleft, $byoyomi) = @_;
    my $black = ( $sente ? "gps" : "csa_" . $opname);
    my $white = (!$sente ? "gps" : "csa_" . $opname);
    my $cmd = "./gpsshogi -v -P1 -c -f '$csafilename' -b $black -w $white "
	. ($sente ? "-s" : "") . " -l $limit -t $table_size -L$table_record_limit -T $timeleft -B $byoyomi"
	    . " -o $csafilename.csa"
		. " -n $nodelimit 2> logs/`date +%Y%m%d%H%M.log`";
    return $cmd;
}

#--- Main routine
my $client = new CsaClient($user, $pass);
$client->connect($host, $port);
$client->login();

$client->send("CHALLENGE\n")
  if ($challenge_needed);

while (1) {
    my ($sente, $csafilename, $opname, $timeleft, $byoyomi)
	= $client->wait_opponent($csafile_basename);
    if ($sente == -1) {
	$client->logout();
	$client->disconnect();
	die "ERR: error in reading csa initial strings";
    }
    if ($sente == -2) {
	warn "rejected";
	next;
    }

    my $command = make_command($sente, $csafilename, $opname, $timeleft, $byoyomi);
    my $program = new GpsShogi($command);
    $program->set_logger($log_handle);

    $client->play($program);

    print STDERR "end game\n";
    last
	unless ($ENV{'LOOP'});
    sleep 30;			# cpu cool down
}

$client->logout();
$client->disconnect();
print "end game\n";
