/* siblingUtil.cc
 */
#include "osl/ppair/siblingUtil.h"
#include "osl/ppair/discriminationInstance.h"
#include "osl/ppair/pairDifference.h"
#include "osl/moveVector.h"
#include "osl/generateAllMoves.h"
#include "osl/generateEscapeMoves.h"
#include "osl/effectUtil.h"
#include "osl/storeMoveAction.h"
#include "osl/progress.h"

void osl::ppair::
SiblingUtil::generateSiblings(const NumEffectState& state, 
			      MoveVector& siblings)
{
  const Player turn = state.getTurn();
  StoreMoveAction store(siblings);
  if (EffectUtil::isKingInCheck(turn, state))
  {
    if (turn == BLACK)
      GenerateEscapeMoves<BLACK,NumEffectState,StoreMoveAction>::
	generateMoves(state, state.getKingPiece<BLACK>(), store);
    else
      GenerateEscapeMoves<WHITE,NumEffectState,StoreMoveAction>::
	generateMoves(state, state.getKingPiece<WHITE>(), store);
  }
  else
  {
    GenerateAllMoves<SimpleBoard,StoreMoveAction>::
      generateMoves(state.getTurn(), state, store);
  }
}

void osl::ppair::
SiblingUtil::generateInstances(NumEffectState& state, 
			       const std::vector<Move>& moves,
			       const Activity& activities,
			       SiblingWeight policy,
			       int progressMin, int progressMax,
			       DiscriminationInstanceArray& out)
{
  out.clear();
  Progress progress(state);
  for (size_t j=0;j<moves.size();j++)
  {
    const Player turn = state.getTurn();

    // 自分の手番で相手の王が利きがある => 直前の手が非合法手
    if (EffectUtil::isKingInCheck(alt(turn), state)
	|| (! state.isValidMove(moves[j]))) 
    {
      std::cerr << "e"; // eState;
      break;
    }

    if (progress.getVal() < progressMin)
      goto next;
    if (progress.getVal() >= progressMax)
      break;

    {
      const Move nextMove = moves[j];

      if (out.size() >= out.capacity())
	return;
      out.push_back();
      DiscriminationInstance& example = out[out.size()-1];
  
      PairDifference::computeDifference(state, progress.getVal(), 
					nextMove, true, activities, example);
      MoveVector siblings;
      if (policy == IGNORE)
	goto next;

      generateSiblings(state, siblings);
      if (policy == DIVIDE)
	example.value *= siblings.size(); // 棋譜の指手を重視
      
      for (size_t k=0; k<siblings.size(); ++k)
      {
	const Move m = siblings[k];
	if (m == nextMove)
	  continue;

	if (out.size() >= out.capacity())
	  return;
	out.push_back();
	DiscriminationInstance& example = out[out.size()-1];
	PairDifference::computeDifference
	  (state, progress.getVal(), m, false, activities, example);
      }
    }

  next:
    ApplyMoveOfTurn::doMove(progress, state, moves[j]);
    state.doMove(moves[j]);
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
