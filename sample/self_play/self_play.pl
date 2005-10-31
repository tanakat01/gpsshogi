#!/usr/bin/perl -w -I../../bin
# "config" を作ったディレクトリで実行
# もしくは -d で config のあるディレクトリを指定
use Getopt::Std;
use strict;
use network::CsaClient;
use network::GpsShogi;

sub usage () {
    print STDERR "$0 [-d directory (default:.)] [01]\n";
    exit 1;
}

### "3-5, 7, 9" => (3,4,5,7,9)
sub make_array ($) {
    my ($range) = @_;
    my @elements = split(/,\s*/, $range);
    my @result;
    foreach my $e (@elements){
	if ($e =~ /^\s*(\d+)\s*-\s*(\d+)\s*$/) {
	    my $f = ($1 < $2) ? $1 : $2;
	    my $l = ($1 < $2) ? $2 : $1;
	    push(@result, ($f .. $l));
	}
	elsif ($e =~ /^\s*(\d+)\s*$/) {
	    push(@result, $1);
	}
	else{
	    warn "skip $e";
	}
    }
    return @result;
}

sub parse_line ($$$){
    my ($result, $line, $keywords) = @_;
    foreach my $key (@$keywords) {
	if ($line =~ /^$key: *(.+)/) {
	    $result->{$key} = $1;
	    return;
	}
    }
    print STDERR "ignored line: $line\n";
}

sub parse_config ($) {
    my ($filename) = @_;
    open CONFIG, "$filename"
	|| die "open $!";
    my $result = {};
    while (<CONFIG>) {
	chomp;
	parse_line($result, $_, ["gamename", "server", "port", 
				 "timeleft", "byoyomi", 
				 "record_file",
				 "record_list",
				 "player0", "player0_command",
				 "player1", "player1_command"]);
    }
    close CONFIG;
    $result->{byoyomi} = 0
	unless defined $result->{byoyomi};
    return $result;
}

sub show_config ($) {
    my ($config) = @_;
    foreach my $key (sort keys %$config) {
	print STDERR "$key: $config->{$key}\n";
    }
}

sub make_gamename ($$$$) {
    my ($gamename,$id,$timeleft,$byoyomi) = @_;
    return $gamename."_".$id."-$timeleft-$byoyomi";
}

# main
$| = 1;
my %options=();
getopts("d:s",\%options);
usage()
    if (@ARGV + 0 != 1);
my $player_zero = ($ARGV[0] == 0);
my $directory = $options{d} ? $options{d} : ".";
my $simulation_only = $options{'s'};
my $config_file = "$directory/config";
my $config = &parse_config($config_file);
&show_config($config);
my $user = $player_zero ? $config->{player0} : $config->{player1};
my $opponent = $player_zero ? $config->{player1} : $config->{player0};
my $pass = $user;
my $client = new CsaClient($user, $pass);
my $original_command
    = $player_zero ? $config->{player0_command} : $config->{player1_command};

sub make_command($$$$) {
    my ($sente_string, $id, $timeleft, $byoyomi) = @_;
    my $file = $config->{record_file};
    my $sente = ($sente_string eq "+");
    my $black = ( $sente ? $user : $opponent);
    my $white = (!$sente ? $user : $opponent);
    my $output = $directory . "/" . ($player_zero ? "0" : "1")
	."/$id$sente_string.csa";
    my $cmd = "$original_command -o '$output' -b $black -w $white "
	. ($sente ? "-s" : "") . " -k $id -T $timeleft -B $byoyomi ";
    $cmd .= "-K $file "
	if ($file);
    $cmd .= "2>$directory/" . ($player_zero ? "0" : "1") . "/`date +%Y%m%d%H%M.log`";
    return $cmd;
}

sub play ($$) {
    my ($id, $sente_string) = @_;
    my $gamename = &make_gamename($config->{gamename}, $id, 
				  $config->{timeleft}, $config->{byoyomi});

    if ($simulation_only) {
	print STDERR "$sente_string $gamename\n";
	print STDERR  make_command($sente_string, $id, 
				   $config->{timeleft}, $config->{byoyomi}),"\n";
	return;
    }

    $client->offer_game_x1($gamename, $sente_string);
    my ($sente, $csafilename, $opname, $timeleft, $byoyomi)
	= $client->wait_opponent("$directory/csa/");
    if ($sente == -1) {
	$client->logout();
	$client->disconnect();
	die "ERR: error in reading csa initial strings";
    }
    if ($sente == -2) {
	die "rejected";
    }

    my $command = make_command($sente_string, $id, $timeleft, $byoyomi);
    my $program = new GpsShogi($command);

    $client->play($program);

    sleep 10;			# cpu cool down
}


unless ($simulation_only){
    mkdir "$directory/csa";
    mkdir "$directory/0";
    mkdir "$directory/1";

    $client->connect($config->{server}, $config->{port});
    $client->login_x1();
}

foreach my $id (make_array($config->{record_list})) {
    if ($player_zero) {
	play($id, "+");
	play($id, "-");
    }
    else{
	play($id, "-");
	play($id, "+");
    }

}

unless ($simulation_only){
    $client->logout();
    $client->disconnect();
}

