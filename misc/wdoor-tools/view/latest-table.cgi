#!/usr/bin/perl -wT
use strict;
use CGI;
use File::Basename;
use URI::Escape;

my $url_base = "http://wdoor.c.u-tokyo.ac.jp/shogi/LATEST/";
my $file_base = "/var/www/shogi/logs/LATEST/";
my $view = "http://wdoor.c.u-tokyo.ac.jp/shogi/tools/view/index.cgi?go_last=on&csa=";

my $ire = '[A-Za-z0-9_@-]+';

sub make_date($){
    my ($record) = @_;
    return $record->{month} . $record->{date}
	. $record->{hour} . $record->{minute} . $record->{second};
}
#!/usr/bin/perl -wT
use strict;
use CGI;
use File::Basename;
use URI::Escape;

my $url_base = "http://wdoor.c.u-tokyo.ac.jp/shogi/LATEST/";
my $file_base = "/var/www/shogi/logs/LATEST/";
my $view = "http://wdoor.c.u-tokyo.ac.jp/shogi/tools/view/index.cgi?go_last=on&csa=";

my $ire = '[A-Za-z0-9_@-]+';

sub make_date($){
    my ($record) = @_;
    return $record->{month} . $record->{date}
	. $record->{hour} . $record->{minute} . $record->{second};
}

sub pickup ($$) {
    my ($begin, $step) = @_;
    my ($sec,$min,$hour,$mday,$mon,$year,$wday,$yday,$isdst)
	= localtime(time);
    $year += 1900;
    $mon += 1;

    my @records;
    opendir DIR, $file_base
	|| die "$!";
    while (my $file=readdir(DIR)) {
	next
	    if $file =~ /^\./;
	next
	    unless $file =~ /^($ire)\+($ire\-[0-9]+-[0-9]+)[\+:]($ire)[\+:]($ire)[\+:]([0-9]{4})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})\.csa$/;
	my $base_file = basename $file;
	my $record = { event => $1, game => $2, sente => $3, gote => $4,
		       year => $5, month => $6, date => $7, hour => $8,
		       minute => $9, second => $10, file => $base_file,
		     };
	next
	    unless (($record->{year} == $year)
		    && ($record->{month} >= $mon -1));
#	next
#	    if ($mday - $record->{date} > 1);
	push(@records, $record);
    }
    closedir DIR;
    my @result = map { $_->{file} }
	sort { make_date($b) cmp make_date($a) } @records;
    my $end = $begin+$step-1;
    $end = $#result
	if ($end > $#result);
    return @result[$begin..$end];
}

sub make_navi($$$) {
    my ($begin, $step, $num_files) = @_;
    print "<div>";
    if ($begin > 0) {
	print "(<a href=\"latest.cgi?begin=".($begin-$step)
	    ."\">previous $step</a>)\n";
    } else {
	print "(previous)\n";
    }
    print "[".($begin)."-".($begin+$num_files)."]\n";
    if ($num_files  == $step) {
	print "(<a href=\"latest-table.cgi?begin=".($begin+$step)
	    ."\">next $step</a>)\n";
    } else {
	print "(next)\n";
    }
    print "</div>\n";
}

sub get_record_info ($)
{
    my ($record) = @_;
    $record->{moves} = 0;
    $record->{result} = 'unknown';
    open CSA, $record->{file}
	|| die "$!";
    while (<CSA>) {
	chomp;
	if (/^[+-][0-9][0-9][0-9][0-9]/) {
	    ++$record->{moves};
	    next;
	}
	if (/^\'summary:([^:]+):([^:]+):([^:]+)/) {
	    $record->{summary} = $_;
	    $record->{reason} = $1;
	    $record->{win} = $3;
	    $record->{lose} = $2;
	    if ($record->{lose} =~ /win$/) {
		my $tmp = $record->{win};
		$record->{win} = $record->{lose};
		$record->{lose} = $tmp;
	    }
	    next
		if ($record->{reason} =~ /abnormal/
		   || $record->{reason} =~ /time up/);
	    if ($record->{win} =~ /win$/) {
		if ($record->{win} =~ /^$record->{sente} win$/) {
		    $record->{result} = 'sente';
		} elsif ($record->{win} =~ /^$record->{gote} win$/) {
		    $record->{result} = 'gote';
		}
	    } elsif ($record->{win} =~ /draw/) {
		$record->{result} = 'draw';
	    }
	    next;
	}
    }
    return $record;
}

sub pickup ($$) {
    my ($begin, $step) = @_;
    my ($sec,$min,$hour,$mday,$mon,$year,$wday,$yday,$isdst)
	= localtime(time);
    $year += 1900;
    $mon += 1;

    my @records;
    opendir DIR, $file_base
	|| die "$!";
    while (my $file=readdir(DIR)) {
	next
	    if $file =~ /^\./;
	next
	    unless $file =~ /^($ire)\+($ire\-[0-9]+-[0-9]+)[\+:]($ire)[\+:]($ire)[\+:]([0-9]{4})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})\.csa$/;
	my $record = { event => $1, game => $2, sente => $3, gote => $4,
		       year => $5, month => $6, date => $7, hour => $8,
		       minute => $9, second => $10, file => $file_base."/".$file,
		     };
	next
	    unless (($record->{year} == $year)
		    && ($record->{month} >= $mon -1));
	$record = get_record_info($record);
#	next
#	    if ($mday - $record->{date} > 1);
	push(@records, $record);
    }
    closedir DIR;
    my @result = 
	sort { make_date($b) cmp make_date($a) } @records;
    my $end = $begin+$step-1;
    $end = $#result
	if ($end > $#result);
    return @result[$begin..$end];
}

sub show($$@) {
    my ($begin, $step, @records) = @_;
    my $i = 0;

    my $num_files = @records + 0;
    print '<div>'."\n";
    if ($num_files == 0) {
	print "no record found\n";
    } else {
	make_navi($begin, $step, $num_files);
	print '<div class="summary" width="90%">'."\n";
	print '<table width="100%" border="0" cellspacing="0" cellpadding="4" summary="summary">'."\n";
	print "<tr><th>date, time</th><th>csa</th><th>black</th><th>white</th><th>moves</th><th>result</th></tr>\n";
	my $printed = 0;
    foreach my $record (@records) {
	my $filename = basename $record->{file};
	my $url = $url_base . $filename;
	next
	    unless $filename =~ /^($ire)\+($ire\-[0-9]+-[0-9]+)[\+:]($ire)[\+:]($ire)[\+:]([0-9]{4})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})([0-9]{2})\.csa$/;
	my $class = ($printed++ % 2) ? "odd" : "even";
	my $header = "$5-$6-$7 $8:$9:$10";
	print '<tr class="'.$class.'">'."<td><a href=\"".$view.uri_escape($url)."\">$header</a></td><td>(<a href=\"".$url."\">csa</a>)</td>";
	if ($record->{result} eq "sente") {
	    print '<td><span class="winner">'."$record->{sente}<span></td>";
	} else {
	    print "<td>$record->{sente}</td>";
	}
	if ($record->{result} eq "gote") {
	    print '<td><span class="winner">'."$record->{gote}<span></td>";
	} else {
	    print "<td>$record->{gote}</td>";
	}
	print '<td align="right">'."$record->{moves}</td><td>$record->{reason}</td>";
	print "</tr>\n";
	++$i;
    }
	print "</table>\n";
	print "</div>\n";
	make_navi($begin, $step, $num_files);
    }
    print "</div>\n";
}

my $query = new CGI;
print $query->header(-charset=>'euc-jp');
print $query->start_html(-title=>'Recent Game Records', -encoding=>"EUC-JP",
			 -lang=>"ja");

my $css = '<link rel="StyleSheet" type="text/css" href="/shogi/shogi.css">';
print "$css\n";
print "<h1>Recent Game Records</h1>";

my $begin = 0;
my $step = 100;
if ($query->param) {
    if (defined $query->param('begin')
	&& ($query->param('begin') =~ /^\d+$/)) {
	$begin = $query->param('begin');
	$begin = 0
	    if ($begin < 0);
    }
    if (defined $query->param('step')
	&& ($query->param('step') =~ /^\d+$/)) {
	$step = $query->param('step');
    }
}

show($begin, $step, &pickup($begin, $step));

print $query->end_html;

# ;;; Local Variables:
# ;;; mode:cperl
# ;;; End:
