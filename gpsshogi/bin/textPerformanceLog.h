/* textPerformanceLog.h
 */
#ifndef _TEXTPERFORMANCELOG_H
#define _TEXTPERFORMANCELOG_H

#include "performanceLog.h"
#include "osl/move.h"
/**
 * mtdfstat, alphabetastat 用の記録用 (text)
 * 
 */
namespace osl
{
  struct TextPerformanceLog : public PerformanceLog
  {
    TextPerformanceLog();
    ~TextPerformanceLog();
    void record(const char *name, Move correctMove,
		Move result, unsigned int nodes,
		unsigned long long clocks,
		int depth);
  };
}


#endif /* _TEXTPERFORMANCELOG_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
