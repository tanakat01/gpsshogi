/* pairDifference.h
 */
#ifndef _PAIRDIFFERENCE_H
#define _PAIRDIFFERENCE_H

#include "osl/numEffectState.h"
#include "osl/eval.h"

namespace osl
{
  class PieceEval;
  namespace ppair
  {
    
    typedef EvalState<NumEffectState,PieceEval> state_t;
    class IndexList;

    struct PairDifference
    {
      /**
       * 増えるもの: 動いた先の駒 と他の(動かなかった)駒の関係
       * 減るもの  : 動いた元の駒 取られた駒 と他の駒の関係
       */
      static void diffWithMove(const state_t& state, Move m,
			       IndexList& added, IndexList& removed);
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
