#ifndef _INSTANCEGENERATOR_H
#define _INSTANCEGENERATOR_H

#include "osl/state/numEffectState.h"
#include "osl/move.h"
#include "osl/stl/vector.h"
namespace osl
{
  namespace ppair
  {
    class DiscriminationInstanceArray;
    /**
     * 棋譜から訓練例を作る
     *
     * TODO: template method にしたほうが良い?
     */
    class InstanceGenerator
    {
    public:
      virtual ~InstanceGenerator() {}
      virtual void generate(size_t matchID,
			    NumEffectState& initial, size_t positionID, 
			    const vector<Move>& moves,
			    DiscriminationInstanceArray& out) = 0;
    };
  } // namespace ppair
} // namespace osl

#endif /* _INSTANCEGENERATOR_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
