package CsaClient;
use strict;
use Socket;

### TODO:
### CSA or X1
### logging or not

sub new ($$$) {
    my ($pkg, $name, $password) = @_;

    my $this = { name => $name,
		 password => $password,
		 verbose => 0,
	       };
    bless $this;
    return $this;
}

sub send ($$)
{
    my ($this, $message) = @_;

    my $socket = $this->{socket};
    die "not connected"
	unless $socket;
    print $socket "$message";
    print STDERR "SEND:$message";
}

sub try_read ($)
{
    my ($this) = @_;
    my $socket = $this->{socket};
    my ($rin, $rout);

    $rin = '';
    vec($rin,fileno($socket),1) = 1;
    my $nfound = select($rout=$rin, undef, undef, 0.001);
    return $this->read()
	if $nfound;
    return undef;
}

sub read ($)
{
    my ($this) = @_;
    my $socket = $this->{socket};
    my $line = <$socket>;
    if (defined $line) {
	print STDERR "RECV:$line";
    } else {
	warn "read from server failed! $!"
    }
    return $line;
}

sub read_skip_chat ($)
{
    my ($this) = @_;
    while (1) {
	my $line = $this->read();
	return $line
	    unless ((defined $line) && ($line =~ /^\#\#\[CHAT\]/));
	$line =~ s/\#\#\[CHAT\]\[[A-Za-z0-9_@-]+\]\s+//;
	if ($line =~ /^([A-Za-z0-9_@-])+\s+(verbose|silent)/) {
	    my $command = $2;
	    if ($this->{name} =~ /$1/) {
		if ($command eq "verbose") {
		    print STDERR "verbose\n";
		    $this->{verbose} = 1;
		} else {
		    print STDERR "silent\n";
		    $this->{verbose} = 0;
		}
	    }
	}
    }
}

sub connect ($$$)
{
    my ($this, $host, $port) = @_;
    print STDERR "SYSTEM:connect to $host:$port\n";

    die "No port" unless $port;
    my $iaddr   = inet_aton($host)               || die "no host: $host";
    my $paddr   = sockaddr_in($port, $iaddr);

    my $proto   = getprotobyname('tcp');
    my $sock;

    socket($sock, PF_INET, SOCK_STREAM, $proto)  || die "socket: $!";
    connect($sock, $paddr)    || die "connect: $!";

    $sock->autoflush (1);
    $this->{socket} = $sock;
    print STDERR "SYSTEM:connected\n";

    sleep 1;
}

sub login_x1 ($)
{
    my ($this) = @_;
    my $user = $this->{name};
    my $pass = $this->{password};
    $this->send("LOGIN $user $pass x1\n");

    my $line;
    do
    {
	$line = $this->read();
    }
    while ($line !~ /LOGIN:$user/);

    die "ERR :$line" 
	unless $line =~ /OK/;
    do
    {
	$line = $this->read();
    }
    while ($line !~ /\#\#\[LOGIN\] \+OK x1/);
    die "ERR :$line" 
	unless $line =~ /OK/;
}

sub logout($)
{
    my ($this) = @_;
    $this->send("LOGOUT\n");

    my $line;
    while (defined ($line = $this->try_read()))
    {
	print $line;
    }
}

sub disconnect ($)
{
    my ($this) = @_;
    close($this->{socket});
}

sub chat ($$)
{
    my ($this, $message) = @_;
    $this->send('%%CHAT ' . $message . "\n");
}
sub chat_com ($$)
{
    my ($this, $message) = @_;
    $this->chat("com: $message")
	if ($this->{verbose});
}

sub offer_game_x1 ($)
{
    my ($this) = @_;
    my ($sec,$min,$hour,$mday,$mon,$year) = localtime(time);
    $year += 1900; $mon += 1;
    print STDERR "SYSTEM:offer_game ($year-$mon-$mday $hour:$min)\n";

    my $gamename = ($ENV{'GAMENAME'} ? $ENV{'GAMENAME'} : "testgps");
    my $sente_string = "*"; # dont care
    if ($ENV{'ISSENTE'}) {
	$sente_string = "+";
    }
    elsif ($ENV{'ISGOTE'}) {
	$sente_string = "-";
    }
    my $game_string = "%%GAME $gamename $sente_string\n"; 
    $this->send($game_string);
}

sub wait_opponent ($$)
{
    print STDERR "SYSTEM: wait_opponent\n";
    my ($this, $csafile_basename) = @_;
    my $sente = -1;
    my $line;
    my $timeleft = 1500;
    my $sente_name = "unknown";
    my $gote_name  = "unknown";

    my ($sec,$min,$hour,$mday,$mon,$year,$wday,$yday,$isdst) = localtime(time);
    $year += 1900; $mon += 1;
    my $csafilename = "$csafile_basename$year-$mon-$mday-$hour:$min:$sec.log";

    while (1)
    {
	$line = $this->read_skip_chat();
	return
	    if (! defined $line);

	if ($line =~ /^\#/) {
	    warn "unexpected $line";
	    next;
	}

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
	    $line = $this->read_skip_chat();

	    print STDERR "SYSTEM:$line";
	    open CSAFILE, "> $csafilename";
	    while (1)
	    {
		$line = $this->read_skip_chat();
		last
		    if ($line =~ /^END Position/);
		print CSAFILE $line
		    unless $line =~ /P[\+|\-]/;
	    }
	    close CSAFILE;
	}
	last
	    if ($line =~ /^END Game_Summary/);
    }

    $this->send("AGREE\n");
    $line = $this->read_skip_chat();
    $sente = -2
	if ($line =~ /^REJECT/);

    return ($sente, $csafilename, ($sente ? $gote_name : $sente_name),
	   $timeleft);
}

# END
return 1;
