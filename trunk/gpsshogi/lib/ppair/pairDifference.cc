/* pairDifference.cc
 */
#include "osl/ppair/pairDifference.h"
#include "osl/ppair/indexList.h"
#include "osl/ppair/discriminationInstance.h"
#include "osl/stat/activityCount.h"
#include "osl/state/numEffectState.h"
#include "osl/eval/ppair/piecePairRawEval.h"

using namespace osl::eval;

int osl::ppair::
PairDifference::applyDifference(int value, 
				const IndexList& added, 
				const IndexList& removed)
{
  for (IndexList::const_iterator p=added.begin(); p!=added.end(); ++p)
    value += PiecePairRawTable::Table.value(*p);
  for (IndexList::const_iterator p=removed.begin(); p!=removed.end(); ++p)
    value -= PiecePairRawTable::Table.value(*p);
  return value;
}

void osl::ppair::
PairDifference::addIf(size_t id, int progress, 
		      const stat::ActivityCount& activity, 
		      DiscriminationInstance& out) 
{
  size_t i1, i2;
  PiecePairIndex::meltIndex(id, i1, i2);
  const unsigned int canon = 
    PiecePairIndex::canonicalIndexOf(i1, i2);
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
PairDifference::diffWithMove(const NumEffectState& state, Move m,
			     IndexList& added, IndexList& removed)
{
  const Position from = m.from();
  const PtypeO fromPtypeO = m.oldPtypeO();
  const unsigned int indexFrom = PiecePairIndex::indexOf(from, fromPtypeO);

  const Position to = m.to();
  const PtypeO toPtypeO = m.ptypeO();
  const unsigned int indexTo  = PiecePairIndex::indexOf(to, toPtypeO);

  const Ptype victim = m.capturePtype(); // maybe empty
  if (victim == PTYPE_EMPTY)
  {
    bool foundFrom = false;
    for(int i=0;i<Piece::SIZE;i++)
    {
      const unsigned int target
	  = PiecePairIndex::indexOfPieceNum(state, i);
      if ((! foundFrom) && (target == indexFrom))
      {
	foundFrom = true;
	continue; 
        // drop の場合複数の駒がindexFrom にマッチすることがあるので
	// (target == indexFrom) の時で最初にでてきたものだけ
	// continue する
      }
      added.push_back(PiecePairIndex::indexOf(target, indexTo));
      removed.push_back(PiecePairIndex::indexOf(target, indexFrom));
    }
    assert(foundFrom);
    added.push_back(PiecePairIndex::indexOf(indexTo, indexTo));
    removed.push_back(PiecePairIndex::indexOf(indexFrom, indexFrom));
  }
  else
  {
    const PtypeO capturedPtypeO = newPtypeO(alt(m.player()), victim);
    const unsigned int indexVictim 
      = PiecePairIndex::indexOf(to, capturedPtypeO);
    const PtypeO ptypeo = captured(capturedPtypeO);
    const unsigned int indexCaptured
	= PiecePairIndex::indexOf(Position::STAND(), ptypeo);

    bool foundFrom = false;
    for(int i=0;i<Piece::SIZE;i++)
    {
      const unsigned int target
	  = PiecePairIndex::indexOfPieceNum(state, i);
      if ((! foundFrom) && (target == indexFrom))
      {
	foundFrom = true;
	continue; // drop の場合複数の駒がindexFrom にマッチすることがある
      }
      if (target == indexVictim)
	continue;
      added.push_back(PiecePairIndex::indexOf(target, indexTo));
      added.push_back(PiecePairIndex::indexOf(target, indexCaptured));
      removed.push_back(PiecePairIndex::indexOf(target, indexFrom));
      removed.push_back(PiecePairIndex::indexOf(target, indexVictim));
    }
    assert(foundFrom);
    removed.push_back(PiecePairIndex::indexOf(indexFrom, indexFrom));
    removed.push_back(PiecePairIndex::indexOf(indexFrom, indexVictim));
    removed.push_back(PiecePairIndex::indexOf(indexVictim, indexVictim));
    added.push_back(PiecePairIndex::indexOf(indexTo, indexTo));
    added.push_back(PiecePairIndex::indexOf(indexTo, indexCaptured));
    added.push_back(PiecePairIndex::indexOf(indexCaptured, indexCaptured));
  }
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
