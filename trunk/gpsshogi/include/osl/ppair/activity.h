/* activity.h
 */
#ifndef _ACTIVITY_H
#define _ACTIVITY_H

#include "osl/piecePairEval.h"
#include <bitset>
namespace osl
{
  namespace ppair
  {
    struct IndexList;
    
    /** 各関係の出現回数が閾値以上かどうかを記憶しておく */
    struct Activity
    {
      typedef std::bitset<PiecePairEvalTable::maxPairIndex> activity_t;
      activity_t counts;
      void load(const char *filename, int threshold);
      bool isEnough(size_t i) const { return counts[i]; }

    };
  }
}

#endif /* _ACTIVITY_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
