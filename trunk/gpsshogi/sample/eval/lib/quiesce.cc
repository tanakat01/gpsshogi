/* quiesce.cc
 */
#include "quiesce.h"
#include "osl/search/sortCaptureMoves.h"
#include "osl/move_order/captureSort.h"
#include "osl/checkmate/immediateCheckmate.h"
#include "osl/eval/evalTraits.h"
#include "osl/effect_util/effectUtil.h"
#include "osl/move_generator/capture_.h"
#include "osl/move_generator/promote_.h"
#include "osl/move_generator/escape_.h"
#include "osl/move_generator/allMoves.h"
#include "osl/move_action/store.h"
#include "osl/move_classifier/check_.h"
#include "osl/apply_move/doUndoMoveLock.h"

gpsshogi::
Table::Table()
{
}

gpsshogi::
Table::~Table()
{
}

gpsshogi::Record *gpsshogi::
Table::allocate(const HashKey& key)
{
  return &table[key];
}

void gpsshogi::
Table::clear()
{
  table.clear();
}

/* ------------------------------------------------------------------------- */

gpsshogi::
Quiesce::Quiesce(Eval *e, int a, int q) 
  : eval(e), state(0), all_moves_depth(a), quiesce_depth(q),
    root_depth_left(0)
{
}

gpsshogi::
Quiesce::~Quiesce()
{
}

void gpsshogi::
Quiesce::clear()
{
  table.clear();
}
    
void gpsshogi::
Quiesce::quiesce(NumEffectState& state,
		 int& value, MoveVector& pv)
{
  quiesce(state, value, pv, -infty(BLACK), infty(BLACK));
}

void gpsshogi::
Quiesce::quiesce(NumEffectState& state,
		 int& value, MoveVector& pv, int alpha, int beta)
{
  assert(alpha != beta);

  const Player turn = state.getTurn();
  if (eval::betterThan(turn, alpha, beta))
    std::swap(alpha, beta);

  key = HashKey::calcHash(state);
  this->state = &state;

  root_depth_left = all_moves_depth + quiesce_depth;
  value = search(alpha, beta, root_depth_left);

  while (true) {
    Record *record = table.allocate(key);
    if (! record->best_move.isNormal())
      break;
    pv.push_back(record->best_move);
    key = key.newHashWithMove(record->best_move);
  }

  this->state = 0;
}

void gpsshogi::
Quiesce::generateTacticalMoves(MoveVector& moves) const
{
  const Player turn = state->getTurn();
  move_action::Store store(moves);
  // capture
  for (int i=0; i<Piece::SIZE; ++i) {
    const Piece piece = state->getPieceOf(i);
    if (! piece.isOnBoardByOwner(alt(turn)))
      continue;

    move_generator::GenerateCapture::generate(turn, *state, piece.position(), 
					      store);
  }
  // promote
  move_generator::GeneratePromote<true>::generate(turn, *state, store);    
  search::SortCaptureMoves::sortByTakeBack(*state, moves);
}

void gpsshogi::
Quiesce::generateAllMoves(MoveVector& moves) const
{
  GenerateAllMoves::generate(state->getTurn(), *state, moves);
  search::SortCaptureMoves::sortByTakeBack(*state, moves);
}

int gpsshogi::
Quiesce::search(int alpha, int beta, int depth_left)
{
  const bool in_full_search = root_depth_left - all_moves_depth < depth_left;

  const Player turn = state->getTurn();
  if (EffectUtil::isKingInCheck(alt(turn), *state))
    return infty(turn);

  const int initial_alpha = alpha;
  int best_value = -infty(turn);
  const bool is_king_in_check = EffectUtil::isKingInCheck(turn, *state);

  if (in_full_search) {
    const int quiesce_value = search(alpha, beta, quiesce_depth);
    if (eval::notLessThan(turn, quiesce_value, beta))
      return quiesce_value;
    best_value = eval::max(turn, best_value, quiesce_value);
    alpha = eval::max(turn, alpha, best_value);
  }
  else {
    if (! is_king_in_check) {
      const int stand_pat = eval->eval(*state);
      if (depth_left <= 0)
	return stand_pat;
      if (eval::notLessThan(turn, stand_pat, beta))
	return stand_pat;
      best_value = eval::max(turn, best_value, stand_pat);
      alpha = eval::max(turn, alpha, best_value);
    }
  }

  // table
  Record *record = table.allocate(key);
  const int checkmate_special_depth = 100;
  if (record->lower_depth >= depth_left) {
    if (eval::betterThan(turn, record->lower_bound, best_value)) {
      if (eval::betterThan(turn, record->lower_bound, alpha)) {
	if (eval::notLessThan(turn, record->lower_bound, beta)) {
	  return record->lower_bound;
	}
	alpha = record->lower_bound;
      }
      best_value = record->lower_bound;
    }
  }
  Move checkmate_move;
  if (! is_king_in_check
      && ImmediateCheckmate::hasCheckmateMove(turn, *state, checkmate_move)) {
    record->best_move = checkmate_move;
    record->lower_depth = record->upper_depth = checkmate_special_depth;
    return record->lower_bound = record->upper_bound = infty(turn);
  }
  if (record->upper_depth >= depth_left) {
    if (eval::betterThan(turn, beta, record->upper_bound)) {
      if (eval::notLessThan(turn, alpha, record->upper_bound)) {
	return record->upper_bound;
      }
      beta = eval::max(turn, alpha, record->upper_bound);
    }
  }

  // move generation
  MoveVector moves;
  if (is_king_in_check) {
    GenerateEscapeKing::generate(*state, moves);
    if (moves.empty()) {
      record->lower_depth = record->upper_depth = checkmate_special_depth;
      return record->lower_bound = record->upper_bound = -infty(turn);
    }
    move_order::CaptureSort::sort(moves.begin(), moves.end());
  }
  else {
    if (in_full_search) {
      generateAllMoves(moves);
    }
    else {
      generateTacticalMoves(moves);
    }
  }
  
  // search
  Move best_move = Move::PASS(turn);
  for (MoveVector::const_iterator p=moves.begin(); p!=moves.end(); ++p) {
    assert(eval::notLessThan(turn, alpha, best_value));
    assert(eval::notLessThan(turn, beta, alpha));
    int value;
    {
      const HashKey old_hash = key;
      DoUndoMoveLock lock(*state, *p);

      key = old_hash.newHashWithMove(*p);
      value = search(beta, alpha, depth_left-1);
      key = old_hash;
    }
    if (eval::betterThan(turn, value, best_value)) {
      if (eval::betterThan(turn, value, alpha)) {
	if (eval::notLessThan(turn, value, beta)) {
	  record->lower_bound = value;
	  record->lower_depth = depth_left;
	  record->best_move = *p;
	  return value;
	}
	alpha = value;
      }
      best_value = value;
      best_move = *p;
    }
  }
  record->upper_bound = alpha;
  record->upper_depth = depth_left;
  if (eval::betterThan(turn, best_value, initial_alpha)) {
    record->lower_bound = best_value;
    record->lower_depth = depth_left;
    if (best_move.isNormal())	// quiesce move is the best in full search
      record->best_move = best_move;
  }
  return best_value;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
