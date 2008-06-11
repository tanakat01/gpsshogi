/* pvGenerator.cc
 */
#include "pvGenerator.h"
#include "pvFile.h"
#include "quiesce.h"
#include "analyzer.h"

#include "osl/record/kisen.h"
#include "osl/rating/bradleyTerry.h"
#include "osl/rating/featureSet.h"
#include "osl/rating/ratingEnv.h"
#include "osl/progress/effect5x3.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/apply_move/applyMove.h"
#include "osl/apply_move/doUndoMoveLock.h"

#include <sstream>
#include <iostream>

static const osl::rating::FeatureSet& feature_set()
{
  return osl::rating::StandardFeatureSet::instance();
}

gpsshogi::KisenAnalyzer::
RecordConfig::RecordConfig(size_t tid, size_t f, size_t l, const std::string& kisen)
  : first(f), last(l), thread_id(tid), kisen_filename(kisen)
{
}

gpsshogi::
KisenAnalyzer::KisenAnalyzer(const RecordConfig& r, const OtherConfig& c, Result *out)
  : record(r), config(c), result(out)
{
}

gpsshogi::
KisenAnalyzer::~KisenAnalyzer()
{
}

bool gpsshogi::
KisenAnalyzer::isCrossValidation() const
{
  return false;
}

void gpsshogi::
KisenAnalyzer::init() 
{
}

void gpsshogi::KisenAnalyzer::operator()()
{
  result->werrors.clear();
  result->skip_by_rating = 0;
  result->node_count = 0;

  init();
  KisenFile kisen_file(record.kisen_filename.c_str());
  KisenIpxFile ipx(rating::BradleyTerry::makeIpx(record.kisen_filename));
  
  for (size_t i=record.first; i<record.last; i++) {
    if (isCrossValidation()) {
      if (i % 4)
	continue;
    }    
    if (i % 100 == 0) {
      if (i % ((record.thread_id == 0) ? 500 : 1000) == 0) {
	std::cerr << i << " ";
      }
      else
	std::cerr << ".";
    }
    if (config.high_rating_only
	&& (ipx.getRating(i, BLACK) < config.min_rating 
	    || ipx.getRating(i, WHITE) < config.min_rating)) {
      ++(result->skip_by_rating);
      continue;
    }
#if 0
  std::cerr << "go quiesce " << i << "\n";
#endif

    NumEffectState state(kisen_file.getInitialState());
    const vector<Move> moves=kisen_file.getMoves(i);

    Quiesce quiesce(config.my_eval, 1, 4); 
    for (size_t j=0; j<moves.size(); j++) {
      const Position opponent_king 
	= state.getKingPosition(alt(state.getTurn()));
      const Player turn = state.getTurn();
      // 自分の手番で相手の王が利きがある => 直前の手が非合法手
      if (state.hasEffectBy(turn, opponent_king)) {
	std::cerr << "e"; // state;
	break;
      }
      progress::Effect5x3 progress(state);
      if (progress.progress16().value() > config.max_progress)
	break;
      if (! isCrossValidation() || (j+config.cross_validation_randomness) % 4 == 0)
	forEachPosition(i, j, quiesce, state, moves[j]);
      result->node_count += quiesce.nodeCount();
      quiesce.clear();
      ApplyMoveOfTurn::doMove(state, moves[j]);
    }
  }
  std::cerr << "#" << std::flush;
}

/* ------------------------------------------------------------------------- */

gpsshogi::
Validator::Validator(const RecordConfig& r, const OtherConfig& c, Result *out)
  : KisenAnalyzer(r, c, out)
{
}

gpsshogi::
Validator::~Validator()
{
}

bool gpsshogi::
Validator::isCrossValidation() const
{
  return true;
}

void gpsshogi::
Validator::forEachPosition(int record_id, int position_id, 
			   Quiesce& quiesce, NumEffectState& state, Move best_move)
{
  double cur_errors = 0.0;
  MoveVector pv;
  pv.push_back(best_move);
  int best_value;
  {
    DoUndoMoveLock l(state, best_move);
    if (! quiesce.quiesce(state, best_value, pv))
      return;
  }
  if (abs(best_value) == quiesce.infty(BLACK))
    return;

  MoveVector moves;
  LegalMoves::generate(state, moves);

  size_t move_id = 0;
  for (MoveVector::const_iterator p=moves.begin(); p!=moves.end(); ++p, ++move_id) {
    if (*p == best_move)
      continue;
    pv.clear();
    int value;
    {
      DoUndoMoveLock l(state, *p);
      pv.push_back(*p);
      const int width = (int)(config.window_by_pawn*config.my_eval->pawnValue());
      if (! quiesce.quiesce(state, value, pv, best_value - width, best_value + width))
	continue;
    }
    if (abs(value) == quiesce.infty(BLACK))
      continue;
    const int turn_coef = (state.getTurn() == BLACK) ? 1 : -1;
    cur_errors += SigmoidUtil::tx((value - best_value)*turn_coef, config.my_eval->pawnValue());
  }
  result->werrors.add(cur_errors);
}

/* ------------------------------------------------------------------------- */

gpsshogi::
PVGenerator::PVGenerator(const std::string& pv_base, bool selection,
			 const RecordConfig& r, const OtherConfig& c, Result *out)
  : KisenAnalyzer(r, c, out),
    pv_filename(pv_file(pv_base, r.thread_id)),
    selection_by_move_rating(selection)
{
}

gpsshogi::
PVGenerator::~PVGenerator()
{
}

const std::string gpsshogi::
PVGenerator::pv_file(const std::string& pv_base, size_t thread_id) 
{
  std::ostringstream ss;
  ss << pv_base << thread_id << ".gz";
  return ss.str();
}

void gpsshogi::
PVGenerator::init() 
{
  pw.reset(new PVFileWriter(pv_filename.c_str()));
}

void gpsshogi::
PVGenerator::forEachPosition(int record_id, int position_id, 
			     Quiesce& quiesce, NumEffectState& state, Move best_move)
{
  MoveVector pv;
  pv.push_back(best_move);
  int best_value;
  {
    DoUndoMoveLock l(state, best_move);
    if (! quiesce.quiesce(state, best_value, pv))
      return;
#ifdef DEBUG_ALL
    std::cerr << "*BEST*\n" << state << pv;
#endif
  }
  if (abs(best_value) == quiesce.infty(BLACK))
    return;

  pw->newPosition(record_id, position_id);
  pw->addPv(pv);

  MoveVector moves;
  if (selection_by_move_rating) {
    static int randomness = 0;
    ++randomness;
    MoveLogProbVector rmoves;
    RatingEnv env;
    env.make(state);
    feature_set().generateLogProb(state, env, 2000, rmoves);
    size_t i=0;
    for (; i<8 && i<rmoves.size(); ++i)
      moves.push_back(rmoves[i].getMove());
    for (; i<16 && i<rmoves.size(); ++i)
      if ((i+randomness) % 3 != 0)
	moves.push_back(rmoves[i].getMove());
    for (; i<32 && i<rmoves.size(); ++i)
      if ((i+randomness) % 2 == 0)
	moves.push_back(rmoves[i].getMove());
    for (; i<64 && i<rmoves.size(); ++i)
      if ((i+randomness) % 4 == 0)
	moves.push_back(rmoves[i].getMove());
    for (;i<rmoves.size(); ++i)
      if ((i+randomness) % 8 == 0)
	moves.push_back(rmoves[i].getMove());
  }
  else {
    LegalMoves::generate(state, moves);
  }

  size_t move_id = 0;
  for (MoveVector::const_iterator p=moves.begin(); p!=moves.end(); ++p, ++move_id) {
    if (*p == best_move)
      continue;

    pv.clear();
    int value;
    {
      DoUndoMoveLock l(state, *p);
      pv.push_back(*p);
      const int width = (int)(config.window_by_pawn*config.my_eval->pawnValue());
      if (! quiesce.quiesce(state, value, pv, best_value - width, best_value + width))
	continue;
    }
    if (abs(value) == quiesce.infty(BLACK))
      continue;
#ifdef DEBUG_PV
    {
      DoUndoMoveStack<NumEffectState> stack;
      Analyzer::makeLeaf(stack, state, pv);
      if (state.hasEffectBy(BLACK, state.getKingPosition<WHITE>())
	  || state.hasEffectBy(WHITE, state.getKingPosition<BLACK>())) {
	// continue;
	std::cerr << state << pv << value << "\n" << record_id << " "
		  << position_id << " " << move_id << "\n";
      }

      assert(! state.hasEffectBy(BLACK, state.getKingPosition<WHITE>()));
      assert(! state.hasEffectBy(WHITE, state.getKingPosition<BLACK>()));
    }
#endif
    pw->addPv(pv);
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
