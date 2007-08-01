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
#include <iostream>

// const size_t debug_time = 472;
const size_t debug_time = (size_t)-1;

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
    root_depth_left(0), time(0)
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
    
bool gpsshogi::
Quiesce::quiesce(NumEffectState& state,
		 int& value, MoveVector& pv)
{
  return quiesce(state, value, pv, -infty(BLACK), infty(BLACK));
}

bool gpsshogi::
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

  size_t depth = 0;  
  while (true) {
    Record *record = table.allocate(key);
    if (! record->best_move.isNormal())
      break;
    if (debug_time != (size_t)-1)
      std::cerr << "time " << record->update_time << " " << record->best_move << "\n";
    if (! (record->lower_bound == value || record->upper_bound == value)) {
      return false;
      std::cerr << state << pv << value << " [" << record->lower_bound << " " << record->upper_bound << "]\n";
      std::cerr << depth << " " << record->lower_depth << " " << record->upper_depth << " " << record->best_move << record->update_time <<"\n";
    }
    assert(record->lower_bound == value || record->upper_bound == value || record->update_time == 0);
    pv.push_back(record->best_move);
    key = key.newHashWithMove(record->best_move);
    ++depth;
  }

  this->state = 0;
  return true;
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
  const bool in_pv = abs(alpha - beta) <= 1;
  const size_t my_time = ++time;
  if (my_time == debug_time) {
    Record *record = table.allocate(key);
    std::cerr << "debug_time node " << my_time << (in_pv ? "pv " : "") << "\n"
	      << *state << "[" << alpha << " " << beta << "] " << depth_left << "\n";
    std::cerr << "record [" << record->lower_bound << " " << record->lower_depth 
	      << "  " << record->upper_bound << " " << record->upper_depth << "] at "
	      << record->update_time << " " << record->best_move << "\n";
  }
  if (debug_time != (size_t)-1 && time >= debug_time+1)
    std::cerr << "\nnew node " << (in_pv ? "pv " : "") << depth_left << " t " 
	      << my_time << " [" << alpha << " " << beta << "] " << history;
  const bool in_full_search = root_depth_left - all_moves_depth < depth_left;

  const Player turn = state->getTurn();
  if (EffectUtil::isKingInCheck(alt(turn), *state))
    return infty(turn);

  const int initial_alpha = alpha;
  int best_value = -infty(turn);
  const bool is_king_in_check = EffectUtil::isKingInCheck(turn, *state);
  Move best_move;

  // TODO: reuset best move
#if 0
  if (in_full_search) {
    // TODO: reuset best move
    const int quiesce_value = search(alpha, beta, quiesce_depth);
    std::cerr << "q " << quiesce_value << " at " << my_time << "\n";
    if (eval::notLessThan(turn, quiesce_value, beta))
      return quiesce_value;
    if (eval::betterThan(turn, quiesce_value, best_value)) {
      Record *record = table.allocate(key);
      best_value = quiesce_value;
      best_move = record->best_move;
      alpha = eval::max(turn, alpha, best_value);
    }
    std::cerr << "q " << best_move << "\n";
  }
#endif
  // TODO: tsumero?
  if (! is_king_in_check) {
    const int stand_pat = eval->eval(*state);
    if (my_time == debug_time-1)
      std::cerr << "stand_pat " << stand_pat << "\n";
    if (depth_left <= 0) {
      return stand_pat;
    }
    if (eval::notLessThan(turn, stand_pat, beta)) {
#if 0
      Record *record = table.allocate(key);
      record->lower_depth = record->upper_depth = depth_left;
      return record->lower_bound = record->upper_depth = stand_pat;
#endif
      return stand_pat;
    }
    if (eval::betterThan(turn, stand_pat, best_value)) {
      best_value = stand_pat;
      best_move = Move::PASS(turn);
      alpha = eval::max(turn, alpha, best_value);
    }
  }

  // table
  Record *record = table.allocate(key);
#if 1
  if (! in_pv)
  {
    int previous_visit = std::max(record->lower_depth, record->upper_depth);
    if (previous_visit > depth_left)
      return infty(turn);
  }
#endif
  const int checkmate_special_depth = 100;

  if (! in_pv && record->lower_depth >= depth_left) {
    if (eval::betterThan(turn, record->lower_bound, best_value)) {
      best_move = record->best_move;
      if (debug_time != (size_t)-1)
	std::cerr << "lower_bound hit " << record->lower_bound << " [" << alpha << " " << beta 
		  << "] at " << my_time << " " << record->update_time << "\n";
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
    record->setValue(my_time, checkmate_special_depth, infty(turn));
    if (my_time == debug_time)
      std::cerr << "checkmate at " << my_time << " " << record->lower_bound << " " << record->lower_depth
		<< " " << record->best_move << "\n";
    return infty(turn);
  }

  if (! in_pv && record->upper_depth >= depth_left) {
    if (eval::betterThan(turn, beta, record->upper_bound)) {
      if (debug_time != (size_t)-1)
	std::cerr << "upper_bound hit " << record->upper_bound << " [" << alpha << " " << beta 
		  << "] at " << my_time << " " << record->update_time << "\n";
      if (eval::notLessThan(turn, alpha, record->upper_bound)) {
	return record->upper_bound;
      }
      beta = record->upper_bound;
    }
  }

  // move generation
  MoveVector moves;
  if (is_king_in_check) {
    GenerateEscapeKing::generate(*state, moves);
    if (moves.empty()) {
      record->setValue(my_time, checkmate_special_depth, -infty(turn));
      return -infty(turn);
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
  
  if (my_time == debug_time-1)
    std::cerr << "time " << my_time << " best_move " << best_move << " " << record->best_move << "\n";
  if (record->best_move.isNormal()) {
    std::reverse(moves.begin(), moves.end());
    moves.push_back(record->best_move);
    std::reverse(moves.begin(), moves.end());
  }
  
  // search
  const int reduction = (moves.size() == 1) ? 0 : 1;
  for (MoveVector::const_iterator p=moves.begin(); p!=moves.end(); ++p) {
    assert(eval::notLessThan(turn, alpha, best_value));
    assert(eval::notLessThan(turn, beta, alpha));
    if (p != moves.end() && *p == record->best_move)
      continue;
    
    int value;
    {
      const HashKey old_hash = key;
      DoUndoMoveLock lock(*state, *p);
      history.push_back(*p);

      key = old_hash.newHashWithMove(*p);
      if (in_pv) {
	value = search(alpha+eval::delta(turn), alpha, depth_left-reduction);
	if (eval::betterThan(turn, value, alpha)) {
	  value = search(beta, alpha, depth_left-reduction);
	}
      }
      else {
	value = search(beta, alpha, depth_left-reduction);
      }
      if (debug_time != (size_t)-1 && time >= debug_time+1)
	std::cerr << "depth " << depth_left << " got " << value << " " << *p << " " << alpha << " " << beta << " at " 
		  << my_time << " " << time << "\n";
      key = old_hash;

      history.pop_back();
    }
    if (eval::betterThan(turn, value, best_value)) {
      if (eval::betterThan(turn, value, alpha)) {
	if (eval::notLessThan(turn, value, beta)) {
	  record->setLowerBound(my_time, depth_left, value, in_pv);
	  record->best_move = *p;
	  if (my_time == debug_time)
	    std::cerr << "debug_time beta cut " << value << " " << record->update_time
		      << " " << record->lower_bound << " " << record->lower_depth << "\n";
	  return value;
	}
	alpha = value;
      }
      best_value = value;
      best_move = *p;
      if (debug_time != (size_t)-1 && my_time == debug_time)
	std::cerr << "time " << my_time << " best move updated " << best_move << "\n";
    }
  }
  record->setUpperBound(my_time, depth_left, best_value, in_pv);
  if (eval::betterThan(turn, best_value, initial_alpha)) {
    assert(in_pv || eval::notLessThan(turn, best_value, record->lower_bound) 
	   || record->lower_depth < depth_left);
    record->setLowerBound(my_time, depth_left, best_value, in_pv);
  }
  if (in_pv
      || record->best_move.isInvalid()) {
    record->best_move = best_move;
    record->update_time = my_time;
  }
  if (in_pv && ! (record->lower_bound == best_value || record->upper_bound == best_value)) {
    std::cerr << "time " << my_time << "\n" 
	      << *state << history << record->lower_bound << " " << record->upper_bound
	      << " " << best_value << " " << initial_alpha << " " << alpha << " " << beta << "\n";
  }
  if (my_time == debug_time-1)
    std::cerr << "time " << my_time << " " << record->best_move << " " << best_move
	      << " " << best_value
	      << " [" << record->lower_bound << " " << record->upper_bound << "]"
	      << record->lower_depth << " " << record->upper_depth << "\n";
  assert(! in_pv || record->lower_bound == best_value || record->upper_bound == best_value);
  return best_value;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
