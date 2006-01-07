/* quiescenceGenerator.cc
 */
#include "osl/ppair/quiescenceGenerator.h"
#include "osl/ppair/captureAnnotations.h"
#include "osl/ppair/discriminationInstance.h"
#include "osl/ppair/pairDifference.h"
#include "osl/ppair/siblingUtil.h"
#include "osl/ppair/indexList.h"
#include "osl/progress/ptypeProgress.h"
#include "osl/eval/pieceEval.h"
#include "osl/container/moveVector.h"
#include "osl/apply_move/applyMove.h"
#include <fstream>
#include <iostream>
osl::ppair::QuiescenceGenerator::
QuiescenceGenerator(const stat::ActivityCount& a, SiblingPolicy p,
		    size_t numMatches, const char *annotationFilename,
		    bool ignore, bool use)
  : activities(a), policy(p), ignoreHotMove(ignore), useProgress(use)
{
  annotations.reset(new CaptureAnnotations[numMatches]);
  std::ifstream is(annotationFilename);
  for (size_t i=0; i<numMatches; ++i)
  {
    annotations[i].loadFrom(is);
  }
  if (! is)
  {
    std::cerr << "cannot read " << annotationFilename << "\n";
  }
}

osl::ppair::QuiescenceGenerator::
~QuiescenceGenerator()
{
}

void osl::ppair::QuiescenceGenerator::
generate(size_t matchID,
	 NumEffectState& state, size_t positionID, 
	 const osl::vector<Move>& moves,
	 DiscriminationInstanceArray& out)
{
  out.clear();

  const CaptureAnnotations& annotation = annotations[matchID];

  PtypeProgress progress(state);
  MoveVector siblings;
  for (size_t j=0;j<moves.size();j++)
  {
    const int progressVal = (useProgress ? progress.progress() : 1);
    const Move nextMove = moves[j];
    siblings.clear();
    if (annotation.isTerminal(j))
      return;
    const int pieceVal = annotation.getAnnotation(j);
    if (ignoreHotMove && pieceVal)
      goto next;
    
    if (policy == IGNORE)
    {
      out.push_back();
      DiscriminationInstance& example = out[out.size()-1];
      PairDifference::computeDifference
	(state, progressVal, nextMove, true, activities, example);
      example.value -= pieceVal; // 駒損得の重みを1に固定
      goto next;
    }
    
    assert(policy == CHAIN);
    if (policy == CHAIN)
    {
      const int takeBackVal
	= PieceEval::computeDiffAfterMove(state.getTurn(), state, nextMove);
      SiblingUtil::generateSiblings(state, siblings);

      for (size_t k=0; k<siblings.size(); ++k)
      {
	const Move m = siblings[k];
	if (m == nextMove)
	  continue;
	// 静けさの判定
	// 本来は QuiescenceSearch を呼ぶ必要があるが，
	// takeBackVal で代用
	const int siblingTakeBack
	  = PieceEval::computeDiffAfterMove(state.getTurn(), state, m);
	if (siblingTakeBack != takeBackVal)
	  continue;
      
	// 棋譜の指手で増える分を登録
	out.push_back();
	DiscriminationInstance& example = out[out.size()-1];
	PairDifference::computeDifference
	  (state, progressVal, nextMove, true, activities, example);
	example.value -= pieceVal; // 駒損得の重みを1に固定

	// sibling (を指さなかったの)で減る分を追加
	IndexList added, removed;
	PairDifference::diffWithMove(state, m, added, removed);
	for (IndexList::const_iterator p=added.begin(); p!=added.end(); ++p)
	{
	  PairDifference::addIf(*p, -progressVal, activities, example);
	}
	for (IndexList::const_iterator p=removed.begin(); p!=removed.end(); ++p)
	{
	  PairDifference::addIf(*p, +progressVal, activities, example);
	}
      }
    }
  next:
    ApplyMoveOfTurn::doMove(progress, state, moves[j]);
    ApplyMoveOfTurn::doMove(state, moves[j]);
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
