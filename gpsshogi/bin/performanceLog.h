/* performanceLog.h
 */
#ifndef _PERFORMANCELOG_H
#define _PERFORMANCELOG_H

#include "osl/move.h"
#include <fstream>
/**
 * mtdfstat, alphabetastat 用の記録の親クラス
 * 
 */
namespace osl
{
  struct PerformanceLog
  {
    virtual ~PerformanceLog() {}
    virtual void record(const char *name, Move correctMove,
			Move result, unsigned int nodes,
			unsigned long long clocks,
			int depth) = 0;
  };
}


#endif /* _PERFORMANCELOG_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
