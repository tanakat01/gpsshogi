/* siblingUtil.h
 */
#ifndef _SIBLINGUTIL_H
#define _SIBLINGUTIL_H

#include "osl/state/numEffectState.h"
#include "osl/ppair/siblingPolicy.h"
#include "osl/stl/vector.h"
namespace osl
{
  namespace container
  {
    class MoveVector;
  }
  using container::MoveVector;
  namespace state
  {
    class PawnMaskState;
  }
  using state::PawnMaskState;
  namespace stat
  {
    class ActivityCount;
  }
  namespace ppair
  {
    struct DiscriminationInstanceArray;
    struct SiblingUtil
    {
      static void generateSiblings(const NumEffectState& state, 
				   MoveVector& siblings);

      /**
       * @param out DiscriminationInstance を書き込む．
       *   最初に clear される．
       */
      static void generateInstances(NumEffectState& initial,
				    const osl::vector<Move>& moves,
				    const stat::ActivityCount& activities,
				    SiblingPolicy policy,
				    DiscriminationInstanceArray& out);
    };
  } // namespace ppair
} // namespace osl

#endif /* _SIBLINGUTIL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
