/* pairDifference.h
 */
#ifndef _PAIRDIFFERENCE_H
#define _PAIRDIFFERENCE_H
#include "osl/move.h"
namespace osl
{
  class BitSimpleState;
  namespace ppair
  {
    
    class IndexList;
    struct PairDifference
    {
      /**
       * 増えるもの: 動いた先の駒 と他の(動かなかった)駒の関係
       * 減るもの  : 動いた元の駒 取られた駒 と他の駒の関係
       */
      static void diffWithMove(const BitSimpleState& state, Move m,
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
