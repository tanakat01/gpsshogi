/* pairDifference.cc
 */
#include "osl/ppair/pairDifference.h"
#include "osl/ppair/indexList.h"
#include "osl/eval.tcc"
#include "osl/pieceEval.h"
#include "osl/piecePairEval.h"

int osl::ppair::
PairDifference::applyDifference(int value, 
				const IndexList& added, 
				const IndexList& removed)
{
  for (IndexList::const_iterator p=added.begin(); p!=added.end(); ++p)
    value += piecePairEvalTable.value(*p);
  for (IndexList::const_iterator p=removed.begin(); p!=removed.end(); ++p)
    value -= piecePairEvalTable.value(*p);
  return value;
}

void osl::ppair::
PairDifference::diffWithMove(const state_t& state, Move m,
			     IndexList& added, IndexList& removed)
{
  const Position from = getFrom(m);
  const Piece fromPiece=state.getPieceAt(from);
  const unsigned int indexFrom = PiecePairEvalTable::indexOf(fromPiece);

  const Position to = getTo(m);
  const PtypeO toPtypeO = promoteWithMask(getPtypeO(fromPiece), 
					  getPromoteMask(m));
  const int indexTo  = PiecePairEvalTable::indexOf(to, toPtypeO);

  const Piece victim = state.getPieceAt(to); // maybe empty
  if (victim == PIECE_EMPTY)
  {
    bool foundFrom = false;
    for(int i=0;i<PIECE_SIZE;i++)
    {
      const unsigned int target
	  = PiecePairEvalTable::getIndexOfPieceNum(state, i);
      if ((! foundFrom) && (target == indexFrom))
      {
	foundFrom = true;
	continue; // drop の場合複数の駒がindexFrom にマッチすることがある
      }
      added.push_front(PiecePairEvalTable::indexOf(target, indexTo));
      removed.push_front(PiecePairEvalTable::indexOf(target, indexFrom));
    }
    assert(foundFrom);
    added.push_front(PiecePairEvalTable::indexOf(indexTo, indexTo));
    removed.push_front(PiecePairEvalTable::indexOf(indexFrom, indexFrom));
  }
  else
  {
    const unsigned int indexVictim = PiecePairEvalTable::indexOf(to, victim);
    const PtypeO ptypeo = captured(getPtypeO(victim));
    const unsigned int indexCaptured
	= PiecePairEvalTable::indexOf(OFFBOARD, ptypeo);

    bool foundFrom = false;
    for(int i=0;i<PIECE_SIZE;i++)
    {
      const unsigned int target
	  = PiecePairEvalTable::getIndexOfPieceNum(state, i);
      if ((! foundFrom) && (target == indexFrom))
      {
	foundFrom = true;
	continue; // drop の場合複数の駒がindexFrom にマッチすることがある
      }
      if (target == indexVictim)
	continue;
      added.push_front(PiecePairEvalTable::indexOf(target, indexTo));
      added.push_front(PiecePairEvalTable::indexOf(target, indexCaptured));
      removed.push_front(PiecePairEvalTable::indexOf(target, indexFrom));
      removed.push_front(PiecePairEvalTable::indexOf(target, indexVictim));
    }
    assert(foundFrom);
    removed.push_front(PiecePairEvalTable::indexOf(indexFrom, indexFrom));
    removed.push_front(PiecePairEvalTable::indexOf(indexFrom, indexVictim));
    removed.push_front(PiecePairEvalTable::indexOf(indexVictim, indexVictim));
    added.push_front(PiecePairEvalTable::indexOf(indexTo, indexTo));
    added.push_front(PiecePairEvalTable::indexOf(indexTo, indexCaptured));
    added.push_front(PiecePairEvalTable::indexOf(indexCaptured, indexCaptured));
  }
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
