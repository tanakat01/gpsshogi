/* siblingUtil.h
 */
#ifndef _SIBLINGUTIL_H
#define _SIBLINGUTIL_H

#include "osl/numEffectState.h"
#include <vector>
namespace osl
{
  class MoveVector;
  namespace ppair
  {
    struct DiscriminationInstanceArray;
    struct Activity;
    struct SiblingUtil
    {
      static void generateSiblings(const NumEffectState& state, 
				   MoveVector& siblings);

      /**
       * generateInstances で sibling に与える重み
       */
      enum SiblingWeight { 
	/** sibling は無視 (instance を作らない) */
	IGNORE, 
	/** sibling は棋譜の指手と同じ重み */
	ONE, 
	/** sibling の重みの合計が棋譜の指手と同じ */
	DIVIDE
      };
      /**
       * @param out DiscriminationInstance を書き込む．
       *   最初に clear される．
       */
      static void generateInstances(NumEffectState& initial, 
				    const std::vector<Move>& moves,
				    const Activity& activities,
				    SiblingWeight policy,
				    int progressMin, int progressMax,
				    DiscriminationInstanceArray& out);
    };
  } // namespace ppair
} // namespace osl

#endif /* _SIBLINGUTIL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:



