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

$| = 1;
#--- Subroutines
sub make_command ($$$$$)
{
    my ($sente, $initial_filename, $opname, $timeleft, $byoyomi) = @_;
    my $record_filename
	= GpsShogi::make_record_filename($initial_filename, $opname);
    my $black = ( $sente ? "gps" : "csa_" . $opname);
    my $white = (!$sente ? "gps" : "csa_" . $opname);
    my $time_string = GpsShogi::make_time_string();
    my $cmd = "./gpsshogi -v -P1 -c -f '$initial_filename' -b $black -w $white "
	. ($sente ? "-s" : "") . " -l $limit -t $table_size -L$table_record_limit -T $timeleft -B $byoyomi"
	    . " -o $record_filename"
		. " -n $nodelimit 2> $logfile_basename$time_string-$opname-gps.log";
    return $cmd;
}

#--- Main routine
my $client = new CsaClient($user, $pass);
$client->connect($host, $port);
$client->login();

$client->send("CHALLENGE\n")
  if ($challenge_needed);

while (1) {
    my ($sente, $initial_filename, $opname, $timeleft, $byoyomi)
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

    my $time_string = GpsShogi::make_time_string();
    my $logfilename = "$logfile_basename$time_string-$opname-comm.log";
    my $log_handle;
    open $log_handle, "> $logfilename" || die "open $! $logfilename";
    print $log_handle "log start - $logfilename\n";

    my $command = make_command($sente, $initial_filename, $opname, $timeleft, $byoyomi);
    print $log_handle "$command\n";
    my $program = new GpsShogi($command);
    $program->set_logger($log_handle);

    $client->play($program);

    print STDERR "end game\n";
    close $log_handle;
    last
	unless ($ENV{'LOOP'});
    sleep 30;			# cpu cool down
}

$client->logout();
$client->disconnect();
print "end game\n";
