/* siblingUtil.h
 */
#ifndef _SIBLINGUTIL_H
#define _SIBLINGUTIL_H

#include "osl/numEffectState.h"
namespace osl
{
  class MoveVector;
  namespace ppair
  {
    struct SiblingUtil
    {
      static void generateSiblings(const NumEffectState& state, 
				   MoveVector& siblings);
    };
  } // namespace ppair
} // namespace osl

#endif /* _SIBLINGUTIL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:



