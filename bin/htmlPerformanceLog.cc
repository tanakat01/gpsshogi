/* htmlPerformanceLog.cc
 */
#include "htmlPerformanceLog.h"
#include "osl/record/csa.h"

osl::HtmlPerformanceLog::
HtmlPerformanceLog(const char *filename, const char *title)
  : os(filename)
{
  os << "<html><head><title>" << title << "</title></head>\n<body>\n";
  os << "<table border=1>\n";
  os << "<tr><td></td><td>search result</td><td>correct move</td>"
     << "<td>#nodes</td><td>cycles</td><td>depth></td></tr>\n";
}

osl::HtmlPerformanceLog::~HtmlPerformanceLog()
{
  os << "</table>\n";
  os << "</body>\n";
}

void osl::HtmlPerformanceLog::
record(const char *name, Move correctMove, Move result, 
       unsigned int nodes, unsigned long long clocks, int depth)
{
  if (correctMove == result)
    os << "<tr bgcolor=\"green\">";
  else
    os << "<tr>";
  os << "<td>" << name << "</td><td>";
  if (correctMove == result)
    os << "OK";
  else
  {
    csaShow(os, result);
  }
  os << "</td><td>";
  csaShow(os, correctMove);
  os << "</td><td align=right>" << nodes << "</td>\n"
     << "\t<td align=right>" << clocks << "</td></tr>\n"
     << "\t<td align=right>" << depth << "</td></tr>\n"
     << std::flush;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
