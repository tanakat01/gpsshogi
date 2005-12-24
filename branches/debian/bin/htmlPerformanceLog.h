/* htmlPerformanceLog.h
 */
#ifndef _HTMLPERFORMANCELOG_H
#define _HTMLPERFORMANCELOG_H

#include "performanceLog.h"
/**
 * mtdfstat, alphabetastat 用の記録
 * 
 * 他でも使うようなら libosl にいれる?
 */
namespace osl
{
  struct HtmlPerformanceLog : public PerformanceLog
  {
    std::ofstream os;
    HtmlPerformanceLog(const char *filename, const char *title);
    ~HtmlPerformanceLog();
    void record(const char *name, Move correctMove, Move result, 
		unsigned int nodes, unsigned long long clocks,
		int depth);
  };
}


#endif /* _HTMLPERFORMANCELOG_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
