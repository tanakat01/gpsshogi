/* pairDifference.cc
 */
#include "osl/ppair/pairDifference.h"
#include "osl/ppair/indexList.h"
#include "osl/ppair/discriminationInstance.h"
#include "osl/stat/activityCount.h"
#include "osl/state/pawnMaskState.h"
#include "osl/eval/ppair/piecePairEval.h"

using namespace osl::eval;

int osl::ppair::
PairDifference::applyDifference(int value, 
				const IndexList& added, 
				const IndexList& removed)
{
  for (IndexList::const_iterator p=added.begin(); p!=added.end(); ++p)
    value += Piece_Pair_Eval_Table.value(*p);
  for (IndexList::const_iterator p=removed.begin(); p!=removed.end(); ++p)
    value -= Piece_Pair_Eval_Table.value(*p);
  return value;
}

void osl::ppair::
PairDifference::addIf(size_t id, int progress, 
		      const stat::ActivityCount& activity, 
		      DiscriminationInstance& out) 
{
  size_t i1, i2;
  PiecePairEvalTable::meltIndex(id, i1, i2);
  const unsigned int canon = 
    PiecePairEvalTable::canonicalIndexOf(i1, i2);
  if (activity.isActive(canon))
  {
    out.data.push_back(Element(canon, progress));
  }
}

void osl::ppair::
PairDifference::computeDifference(const NumEffectState& state, int progress, 
				  Move m, bool supported, 
				  const stat::ActivityCount& activities,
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
}

void osl::ppair::
PairDifference::diffWithMove(const PawnMaskState& state, Move m,
			     IndexList& added, IndexList& removed)
{
  const Position from = m.from();
  const PtypeO fromPtypeO = m.oldPtypeO();
  const unsigned int indexFrom = PiecePairEvalTable::indexOf(from, fromPtypeO);

  const Position to = m.to();
  const PtypeO toPtypeO = m.ptypeO();
  const unsigned int indexTo  = PiecePairEvalTable::indexOf(to, toPtypeO);

  const Ptype victim = m.capturePtype(); // maybe empty
  if (victim == PTYPE_EMPTY)
  {
    bool foundFrom = false;
    for(int i=0;i<Piece::SIZE;i++)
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
    const PtypeO capturedPtypeO = newPtypeO(alt(m.player()), victim);
    const unsigned int indexVictim 
      = PiecePairEvalTable::indexOf(to, capturedPtypeO);
    const PtypeO ptypeo = captured(capturedPtypeO);
    const unsigned int indexCaptured
	= PiecePairEvalTable::indexOf(Position::STAND(), ptypeo);

    bool foundFrom = false;
    for(int i=0;i<Piece::SIZE;i++)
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
