/* siblingUtil.cc
 */
#include "osl/ppair/siblingUtil.h"
#include "osl/ppair/discriminationInstance.h"
#include "osl/ppair/pairDifference.h"
#include "osl/move_generator/allMoves.h"
#include "osl/move_generator/escape.h"
#include "osl/move_action/store.h"
#include "osl/simpleBoard.h"
#include "osl/moveVector.h"
#include "osl/effectUtil.h"
#include "osl/progress.h"
#include "osl/pieceEval.h"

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
    AllMoves<SimpleBoard,move_action::Store>::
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
			       const std::vector<Move>& moves,
			       const Activity& activities,
			       SiblingPolicy policy,
			       DiscriminationInstanceArray& out)
{
  out.clear();
  Progress progress(state);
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
      PairDifference::computeDifference(state, progress.getVal(), 
					nextMove, true, activities, example);
      example.value -= pieceVal; // 駒損得の重みを1に固定
    }
    if (policy == IGNORE)
      goto next;

    generateSiblings(state, siblings);
    if (policy == DIVIDE)
    {
      const size_t exampleIndex = out.size()-1;
      // 棋譜の指手を重視 正例と負例の数が同じになるように調整
      for (size_t i=2; i<siblings.size(); ++i)
      {
	out.push_back(out[exampleIndex]); 
        // reference が無効になるので example は使えない
      }
    }
      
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
      DiscriminationInstance& example = out[out.size()-1];
      PairDifference::computeDifference
	(state, progress.getVal(), m, false, activities, example);
      example.value -= siblingPieceVal;	// 駒損得の重みを1に固定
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
