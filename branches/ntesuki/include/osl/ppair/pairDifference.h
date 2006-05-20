/* pairDifference.h
 */
#ifndef _PAIRDIFFERENCE_H
#define _PAIRDIFFERENCE_H
#include "osl/move.h"
#include "osl/state/numEffectState.h"
namespace osl
{
  class PawnMaskState;
  namespace stat
  {
    class ActivityCount;
  }
  namespace ppair
  {
    class IndexList;
    class DiscriminationInstance;
    struct PairDifference
    {
      /**
       * 増えるもの: 動いた先の駒 と他の(動かなかった)駒の関係
       * 減るもの  : 動いた元の駒 取られた駒 と他の駒の関係
       */
      static void diffWithMove(const PawnMaskState& state, Move m,
			       IndexList& added, IndexList& removed);

     /**
      * state に m を指した後との局面の差分を取り out に出力する
      */
      static void computeDifference(const NumEffectState& state, 
				    int progress, Move m,
				    bool supported, const stat::ActivityCount&,
				    DiscriminationInstance& out);
      /** 
       * index が閾値以上なら out に加える
       */
      static void addIf(size_t index, int progress, 
			const stat::ActivityCount&, 
			DiscriminationInstance& out);



      /** value に差分を足し込む */
      static int applyDifference(int value, 
				 const IndexList& added, 
				 const IndexList& removed);
    };

  } // namespace ppair
} // namespace osl

#endif /* _PAIRDIFFERENCE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
