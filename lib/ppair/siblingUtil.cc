/* siblingUtil.cc
 */
#include "osl/ppair/siblingUtil.h"
#include "osl/moveVector.h"
#include "osl/generateAllMoves.h"
#include "osl/generateEscapeMoves.h"
#include "osl/effectUtil.h"
#include "osl/storeMoveAction.h"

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


/* ------------------------------------------------------------------------- */
