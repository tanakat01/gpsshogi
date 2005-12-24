/* textPerformanceLog.cc
 */
#include "textPerformanceLog.h"
#include "osl/record/csa.h"
#include <iostream>

osl::TextPerformanceLog::
TextPerformanceLog()
{
}

osl::TextPerformanceLog::~TextPerformanceLog()
{
}

void osl::TextPerformanceLog::
record(const char *name, Move correctMove, Move result, 
       unsigned int nodes, unsigned long long clocks, int depth)
{
  std::cout << name << "\t";
  if (correctMove == result)
    std::cout << "OK";
  else
  {
    csaShow(std::cout, result);
  }
  std::cout << "\t";
  csaShow(std::cout, correctMove);
  std::cout << "\t" << nodes
	    << "\t" << clocks 
	    << "\t" << depth << std::endl
	    << std::flush;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
