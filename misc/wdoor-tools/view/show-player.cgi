#!/usr/bin/perl -w
use strict;

use CGI;
use File::Basename;
use URI::Escape;
use FileHandle;
use YAML::Tiny;

my $url_base = "http://wdoor.c.u-tokyo.ac.jp/shogi/logs/";
my $file_base = "/var/www/shogi/logs/";
my $event = "LATEST";
my $filter = undef;
my $user = undef;
my $user_plus = undef;
my $user_at = undef;
my $show_self_play = 0;
my $view = "http://wdoor.c.u-tokyo.ac.jp/shogi/tools/view/index.cgi?go_last=on&amp;csa=";
my $table = "http://wdoor.c.u-tokyo.ac.jp/shogi/tools/view/latest-table.cgi?";
my $show_player = "http://wdoor.c.u-tokyo.ac.jp/shogi/tools/view/show-player.cgi?";

my $ire = '[A-Za-z0-9_@-]+';

my @todays_result = (0,0,0);
my %todays_win;
my %todays_loss;

sub make_today ($) {
    my ($offset) = @_;
    my ($sec,$min,$hour,$mday,$mon,$year) = localtime(time+$offset);
    $year += 1900; $mon += 1;
    return sprintf('%04d%02d%02d', $year, $mon, $mday);
}

my $today = make_today(0);
my $yesterday = make_today(-86400);
my $ago7days = make_today(-86400*7);

sub make_date($){
    my ($record) = @_;
    return $record->{month} . $record->{date}
	. $record->{hour} . $record->{minute} . $record->{second};
}

sub yaml_name($$) {
    my ($filter,$date) = @_;
    my $yaml = "players";
    $yaml .= "-$filter"
	if ($filter);
    $yaml .= "-$date"
	if ($date);
    return $yaml.".yaml";
}

sub read_rating ($) {
    my ($filename) = @_;
    my $yaml = YAML::Tiny->new;
    $yaml = YAML::Tiny->read($filename);

    my $rating = {};
    my $root = $yaml->[0]->{players};
    foreach my $gid (keys %$root) {
	my $group = $root->{$gid};
	foreach my $user (keys %$group) {
	    $rating->{$user} = $group->{$user};
	}
    }
    return $rating;
}
sub find_rating ($$) {
    my ($filename, $user) = @_;
    my $rating = read_rating($filename);
    foreach my $player (keys %$rating) {
	return ($rating->{$player},$player)
	    if ($player =~ /^$user\+/);
    }
    return (undef,undef);
}

sub uniq (@) {
    my $prev = 'nonesuch';
    my @result = grep($_ ne $prev && (($prev) = $_), sort @_);
    return @result;
}

sub player_link ($) {
    my ($player) = @_;
    $player =~ /([^@]+)(@.*)*/;
    return '<a href="'.$show_player.'&amp;user='.$player.'">'."$1</a>$2";
}

sub pickup ($$$$$$) {
    my ($indexname, $file_base, $begin, $step, $filter) = @_;
    my ($sec,$min,$hour,$mday,$mon,$year,$wday,$yday,$isdst)
	= localtime(time);
    $year += 1900;
    $mon += 1;

    my @records;
    open INDEX, $file_base."/$indexname"
	|| die "$!";
    while (my $line=<INDEX>) {
	my ($file, $sente, $gote, $moves, $time_black, $time_white,
	    $result, $reason) = split(/\s+/,$line,8);
	next
	    if ($filter && $file !~ /$filter/);
	next
	    unless $file =~ /^($ire)\+($ire\-[0-9]+-[0-9]+)[\+:]($ire)[\+:]($ire)[\+:]([0-9]{4})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})\.csa$/;
	my $record = { event => $1, game => $2, sente => $3, gote => $4,
		       year => $5, month => $6, date => $7, hour => $8,
		       minute => $9, second => $10, file => $file_base."/".$file,
		     };
	$record->{moves}  = $moves;
	$record->{time}   = [$time_black, $time_white];
	$record->{result} = $result;
	$record->{reason} = $reason;
	next
	    unless (($record->{year} == $year)
		    && ($record->{month} >= $mon -1));
	next
	    if ($user
		&& $record->{sente} !~ /^$user(@.*)*$/
		&& $record->{gote} !~ /^$user(@.*)*$/);
	next
	    if ($show_self_play == 0
		&& substr($record->{sente}, 0, 3)
		eq substr($record->{gote}, 0, 3));
	push(@records, $record);
	if ($file =~ /$today/o) {
	    if ($record->{result} eq "sente") {
		if ($record->{sente} =~ /^$user(@.*)*$/) {
		    $todays_result[0]++;
		    $todays_win{$record->{gote}}++;
		} else {
		    $todays_result[1]++;
		    $todays_loss{$record->{sente}}++;
		}
	    } elsif ($record->{result} eq "gote") {
		if ($record->{sente} =~ /^$user(@.*)*$/) {
		    $todays_result[1]++;
		    $todays_loss{$record->{gote}}++;
		} else {
		    $todays_result[0]++;
		    $todays_win{$record->{sente}}++;
		}
	    } elsif ($record->{result} eq "draw") {
		$todays_result[2]++;
	    }
	}
    }
    close INDEX;
    my @result =
	sort { make_date($b) cmp make_date($a) } @records;
    my $end = $begin+$step-1;
    $end = $#result
	if ($end > $#result);
    return @result[$begin..$end];
}

sub make_match_link($$) {
    my ($sente,$gote) = sort({$a cmp $b} @_);
    my ($sec,$min,$hour,$mday,$mon,$year,$wday,$yday,$isdst)
	= localtime(time);
    $year += 1900;
    $mon += 1;
    return sprintf('%shtml/%04d-%02d-%s-%s.html',
		   $url_base,$year,$mon,$sente,$gote);
}

sub show($$@) {
    my ($begin, $step, @records) = @_;
    my $i = 0;

    my $num_files = @records + 0;
    print '<div>'."\n";
    if ($num_files == 0) {
	print "no record found in $event";
	print ", user $user"
	    if ($user);
	print ", event $filter"
	    if ($filter);
	print "\n";
    } else {
	print '<div class="summary">'."\n";
	print '<table width="100%" border="0" cellspacing="0" cellpadding="4" summary="summary">'."\n";
	print "<tr><th>date, time</th><th>csa</th><th>black</th><th>sec</th><th>/</th><th>white</th><th>sec</th><th>moves</th><th>result</th></tr>\n";
	my $printed = 0;
    foreach my $record (@records) {
	my $filename = basename $record->{file};
	my $url = $url_base . $filename;
	next
	    unless $filename =~ /^($ire)\+($ire\-[0-9]+-[0-9]+)[\+:]($ire)[\+:]($ire)[\+:]([0-9]{4})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})\.csa$/;
	my $class = ($printed++ % 2) ? "odd" : "even";
	my $header = "$5-$6-$7 $8:$9:$10";
	print '<tr class="'.$class.'">'."<td><a href=\"".$view.uri_escape($url)."\">$header</a></td><td>(<a href=\"".$url."\">csa</a>)</td>";
	# sente
	print '<td>';
	print '<span class="winner">'
	    if ($record->{result} eq "sente");
	print &player_link($record->{sente});
	print "*</span>"
	    if ($record->{result} eq "sente");
	print "</td>";
	print '<td align="right">'.$record->{time}[0]."</td>";
	print '<td><a href="'.make_match_link($record->{sente},$record->{gote})
	    .'">'."v.s.".'</a></td>';
	# gote
	print '<td>';
	print '<span class="winner">'
	    if ($record->{result} eq "gote");
	print &player_link($record->{gote});
	print "*</span>"
	    if ($record->{result} eq "gote");
	print "</td>";

	print '<td align="right">'.$record->{time}[1]."</td>";
	print '<td align="right">'."$record->{moves}</td><td>$record->{reason}</td>";
	print "</tr>\n";
	++$i;
    }
	print "</table>\n";
	print "</div>\n";
    }
    print "</div>\n";
}

my $query = new CGI;
print $query->header(-charset=>'euc-jp');
print $query->start_html(-title=>'Player Statistics', -encoding=>"EUC-JP",
			 -lang=>"ja",
			 -style=>{'src'=>'/shogi/shogi.css'},
);

my $begin = 0;
my $step = 20;
if ($query->param) {
    if (defined $query->param('event')
	&& ($query->param('event') =~ /^[A-z0-9-]+$/)) {
	$event = $query->param('event');
    }
    if (defined $query->param('filter')
	&& ($query->param('filter') =~ /^[A-z0-9-]+$/)) {
	$filter = $query->param('filter');
    }
    if (defined $query->param('user')
	&& ($query->param('user') =~ /^[A-Za-z0-9-_@]+$/)) {
	$user = $query->param('user');
	$user_at = $user;
	$user =~ s/@[^+]*//;
	$user_plus = $user;
	$user =~ s/\+.*//;
	$user_at =~ s/\+.*//;
    }
    if (defined $query->param('show_self_play')) {
	$show_self_play = 1;
    }
}

$url_base  .= $event . "/";
$file_base .= $event . "/";

my $options = "event=$event&amp;filter=$filter";
$options .= "&amp;show_self_play=1"
    if ($show_self_play);
$table       .= $options;
$show_player .= $options;

print "<h1>Player Statistics: ";
print " $user";
print " ($filter) "
    if ($filter);
print "</h1>\n";

if ($user) {
    my @playing = &pickup("playing.txt", $file_base, $begin, $step, $filter);
    my @finished = &pickup("finished.txt", $file_base, $begin, $step, $filter);

    my $yaml_name = yaml_name($filter,undef);
    my $yaml_html = $yaml_name; $yaml_html =~ s/yaml/html/;
    print "<h2><a href=\"$url_base$yaml_html\">Current Status</a></h2>\n";
    my $yaml_file = "$file_base/".$yaml_name;
    my ($my_rating,$user_trip) = find_rating($yaml_file, $user);

    my $yaml_name_old = yaml_name($filter,$yesterday);
    my ($my_rating_old) = find_rating("$file_base/rating/$yaml_name_old", $user);

    my $yaml_name_old7 = yaml_name($filter,$ago7days);
    my ($my_rating_old7) = find_rating("$file_base/rating/$yaml_name_old7", $user);

    if ($my_rating) {
	my $abegin="";
	my $aend = "";
	if ($my_rating->{rate}) {
	    $abegin = "<a href=\"".$url_base."rating/g/$user_trip-large.png\">";
	    $aend = "</a>";
	}
	print "<div>\n";
	print "<table cellspacing=0 cellpadding=4 class=\"summary\"><tr>\n";
	print "<th>rating (&Delta;day, &Delta;week)</th><th>approximated R in shogi club 24<th>wins (today)</th><th>losses (today)</th><th>%</th><th>last played</th></tr>\n";
	printf "<tr><td align=\"center\">%d ($abegin%+d, %+d$aend)</td>",
	    $my_rating->{rate}, $my_rating->{rate} - $my_rating_old->{rate},
		$my_rating->{rate} - $my_rating_old7->{rate};
	printf "<td align=\"center\">%d</td>\n",
	    $my_rating->{rate}+550;
	printf "<td align=\"center\">%d (%d)</td>\n",
	    $my_rating->{win}, $todays_result[0];
	printf "<td align=\"center\">%d (%d)</td>",
	    $my_rating->{loss}, $todays_result[1];
	printf "<td align=\"center\">%.3f</td>",
	    $my_rating->{win}/($my_rating->{win}+$my_rating->{loss});
	my $date = $my_rating->{last_modified};
	$date =~ s/\+09:00//;
	print "<td align=\"center\">$date</td></tr>\n";
	print "</table>\n";
	print "</div>\n";
    }
    if (@playing) {
	print "<h2><a href=\"$table\">Now Playing</a></h2>\n";
	show($begin, $step, @playing);
    }
    if ($todays_result[0]+$todays_result[1]) {
	print "<h2><a href=\"$table\">Today's Summary</a></h2>\n";
	print "<table cellspacing=0 cellpadding=4  class=\"summary\">\n";
	print "<tr><th>v.s.</th><th>wins</th><th>losses</th><th>%</th></tr>\n";
	my $printed = 0;
	foreach my $opponent (uniq(keys %todays_win, keys %todays_loss)) {
	    my $class = ($printed++ % 2) ? "odd" : "even";
	    printf "<tr class=\"$class\"><td align=\"center\">%s</td><td align=\"right\">%d</td><td align=\"right\">%d</td><td align=\"right\"><a href=\"%s\">%.2f</a></td></tr>\n",
		&player_link($opponent),
		$todays_win{$opponent}, $todays_loss{$opponent},
		make_match_link($user_at, $opponent),
		$todays_win{$opponent}/($todays_win{$opponent}+$todays_loss{$opponent});
	}
	print "</table>\n";
    }
    my $monthly = $url_base."html/#".$user."-0";
    print "<h2><a href=\"$monthly\">Monthly Summary</a></h2>\n";
    print "<h2>Game History</h2>\n";
    print '<div><a href="'.$table."&amp;user=$user".'">more</a>'."</div>\n";
    show($begin, $step, @finished);
    print '<div><a href="'.$table."&amp;user=$user".'">more</a>'."</div>\n";
}

print $query->end_html;


# ;;; Local Variables:
# ;;; mode:cperl
# ;;; End:
