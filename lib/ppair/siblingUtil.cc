/* siblingUtil.cc
 */
#include "osl/ppair/siblingUtil.h"
#include "osl/ppair/discriminationInstance.h"
#include "osl/ppair/pairDifference.h"
#include "osl/move_generator/allMoves.h"
#include "osl/move_generator/escape_.h"
#include "osl/move_action/store.h"
#include "osl/state/simpleState.h"
#include "osl/container/moveVector.h"
#include "osl/effect_util/effectUtil.h"
#include "osl/progress/ptypeProgress.h"
#include "osl/eval/pieceEval.h"
#include "osl/apply_move/applyMove.h"
#include <iostream>
void osl::ppair::
SiblingUtil::generateSiblings(const NumEffectState& state, 
			      MoveVector& siblings)
{
  using namespace move_generator;
  
  const Player turn = state.getTurn();
  move_action::Store store(siblings);
  if (EffectUtil::isKingInCheck(turn, state))
  {
    if (turn == BLACK)
      Escape<BLACK,NumEffectState,move_action::Store>::
	generateMoves(state, state.getKingPiece<BLACK>(), store);
    else
      Escape<WHITE,NumEffectState,move_action::Store>::
	generateMoves(state, state.getKingPiece<WHITE>(), store);
  }
  else
  {
    AllMoves<NumEffectState,move_action::Store>::
      generateMoves(turn, state, store);
  }
}

namespace osl
{
  namespace 
  {
    const int hotnessThreshold = 100;
    // 捨駒などは読みの入った手ということで，例からはずすために
    // 用いる
    bool isHotMove(Player P, int pieceEval)
    {
      if (P == BLACK)
	return pieceEval < -hotnessThreshold;
      return pieceEval > hotnessThreshold;
    }
  } // anonymous namespace
} // namespace osl

void osl::ppair::
SiblingUtil::generateInstances(NumEffectState& state,
			       const osl::vector<Move>& moves,
			       const stat::ActivityCount& activities,
			       SiblingPolicy policy,
			       DiscriminationInstanceArray& out)
{
  std::cerr << "2003-10-05 this code is not maintained and will be removed soon\n";
  
  out.clear();
  PtypeProgress progress(state);
  MoveVector siblings;
  for (size_t j=0;j<moves.size();j++)
  {
    const Move nextMove = moves[j];
    siblings.clear();
    const int pieceVal 
      = PieceEval::computeDiffAfterMoveMulti(state.getTurn(), state, nextMove);
    if (isHotMove(state.getTurn(), pieceVal))
      goto next;
    
    out.push_back();
    {
      DiscriminationInstance& example = out[out.size()-1];
      PairDifference::computeDifference(state, progress.progress(), 
					nextMove, true, activities, example);
      example.value -= pieceVal; // 駒損得の重みを1に固定
    }
    if (policy == IGNORE)
      goto next;

    assert(policy == CHAIN);
    generateSiblings(state, siblings);

    for (size_t k=0; k<siblings.size(); ++k)
    {
      const Move m = siblings[k];
      if (m == nextMove)
	continue;

      const int siblingPieceVal 
	= PieceEval::computeDiffAfterMoveMulti(state.getTurn(), state, m);
      if (abs(siblingPieceVal - pieceVal) > hotnessThreshold)
	continue;
      
      out.push_back();
      // 棋譜の正例を足す部分をここにいれる必要がある．
      DiscriminationInstance& example = out[out.size()-1];
      PairDifference::computeDifference
	(state, progress.progress(), m, false, activities, example);
      example.value -= siblingPieceVal;	// 駒損得の重みを1に固定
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
