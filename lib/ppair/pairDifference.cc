/* pairDifference.cc
 */
#include "osl/ppair/pairDifference.h"
#include "osl/ppair/indexList.h"
#include "osl/ppair/discriminationInstance.h"
#include "osl/ppair/activity.h"
#include "osl/bitSimpleState.h"
#include "osl/piecePairEval.h"
#include "osl/pieceEval.h"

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
PairDifference::addIf(size_t id, int progress, const Activity& activity, 
		      DiscriminationInstance& out) 
{
  unsigned int i1, i2;
  PiecePairEvalTable::meltIndex(id, i1, i2);
  const unsigned int canon = 
    PiecePairEvalTable::canonicalIndexOf(i1, i2);
  if (activity.isEnough(canon))
  {
    out.data.push_back(Element(canon, progress));
  }
}

void osl::ppair::
PairDifference::computeDifference(const NumEffectState& state, int progress, 
				  Move m, 
				  bool supported, const Activity& activities,
				  DiscriminationInstance& out)
{
  const Player turn = state.getTurn();
  out.clear();
  out.value = ((supported ^ (turn == WHITE)) ? 1 : -1);
  
  IndexList added, removed;
  PairDifference::diffWithMove(state, m, added, removed);
  
  for (IndexList::const_iterator p=added.begin(); p!=added.end(); ++p)
  {
    addIf(*p, progress, activities, out);
  }
  for (IndexList::const_iterator p=removed.begin(); p!=removed.end(); ++p)
  {
    addIf(*p, -progress, activities, out);
  }

  const int pieceVal 
    = PieceEval::computeDiffAfterMove(state.getTurn(), state, m);
  // FIXME: 0番目が PiecePairEvalTable で使われないことに依存
  out.data.push_back(Element(0, pieceVal));
}

void osl::ppair::
PairDifference::diffWithMove(const BitSimpleState& state, Move m,
			     IndexList& added, IndexList& removed)
{
  const Position from = getFrom(m);
  const PtypeO fromPtypeO = getOldPtypeO(m);
  const unsigned int indexFrom = PiecePairEvalTable::indexOf(from, fromPtypeO);

  const Position to = getTo(m);
  const PtypeO toPtypeO = getPtypeO(m);
  const unsigned int indexTo  = PiecePairEvalTable::indexOf(to, toPtypeO);

  const Ptype victim = getCapturePtype(m); // maybe empty
  if (victim == PTYPE_EMPTY)
  {
    bool foundFrom = false;
    for(int i=0;i<PIECE_SIZE;i++)
    {
      const unsigned int target
	  = PiecePairEvalTable::getIndexOfPieceNum(state, i);
      if ((! foundFrom) && (target == indexFrom))
      {
	foundFrom = true;
	continue; 
        // drop の場合複数の駒がindexFrom にマッチすることがあるので
	// (target == indexFrom) の時で最初にでてきたものだけ
	// continue する
      }
      added.push_back(PiecePairEvalTable::indexOf(target, indexTo));
      removed.push_back(PiecePairEvalTable::indexOf(target, indexFrom));
    }
    assert(foundFrom);
    added.push_back(PiecePairEvalTable::indexOf(indexTo, indexTo));
    removed.push_back(PiecePairEvalTable::indexOf(indexFrom, indexFrom));
  }
  else
  {
    const PtypeO capturedPtypeO = newPtypeO(alt(getPlayer(m)), victim);
    const unsigned int indexVictim 
      = PiecePairEvalTable::indexOf(to, capturedPtypeO);
    const PtypeO ptypeo = captured(capturedPtypeO);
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
      added.push_back(PiecePairEvalTable::indexOf(target, indexTo));
      added.push_back(PiecePairEvalTable::indexOf(target, indexCaptured));
      removed.push_back(PiecePairEvalTable::indexOf(target, indexFrom));
      removed.push_back(PiecePairEvalTable::indexOf(target, indexVictim));
    }
    assert(foundFrom);
    removed.push_back(PiecePairEvalTable::indexOf(indexFrom, indexFrom));
    removed.push_back(PiecePairEvalTable::indexOf(indexFrom, indexVictim));
    removed.push_back(PiecePairEvalTable::indexOf(indexVictim, indexVictim));
    added.push_back(PiecePairEvalTable::indexOf(indexTo, indexTo));
    added.push_back(PiecePairEvalTable::indexOf(indexTo, indexCaptured));
    added.push_back(PiecePairEvalTable::indexOf(indexCaptured, indexCaptured));
  }
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
