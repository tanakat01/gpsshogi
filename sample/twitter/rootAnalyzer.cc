/* rootAnalyzer.cc
 */
#include "rootAnalyzer.h"
#include "osl/checkmate/dualDfpn.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/apply_move/applyMove.h"
#include "osl/record/ki2.h"
#include "osl/record/psn.h"
#include "osl/record/kanjiCode.h"
#include <boost/ptr_container/ptr_vector.hpp>

using namespace osl;
const int checkmate_limit = 1000000/2;

class RootAnalyzer
{
public:
  virtual ~RootAnalyzer();
  virtual bool match(const NumEffectState& src, const vector<Move>& moves,
		     int last_move,
		     std::string& japanese_euc, std::string& english)=0;
};
RootAnalyzer::~RootAnalyzer()
{
}

class CheckmateAnalyzer : public RootAnalyzer
{
public:
  bool match(const NumEffectState& src, const vector<Move>& moves,
	     int last_move,
	     std::string& japanese_euc, std::string& english);
};
bool 
CheckmateAnalyzer::match(const NumEffectState& src, const vector<Move>& moves,
			 int last_move,
			 std::string& japanese_euc, std::string& english)
{
    if (! src.inCheck() || last_move < 0)
	return false;
    
    DualDfpn dfpn;
    NumEffectState s(src);
    const bool loss
	= dfpn.isLosingState(checkmate_limit*2, s, HashKey(s), PathEncoding(s.getTurn()),
			     moves[last_move]);
    if (! loss) 
	return false;
    japanese_euc = "詰み";
    english = "checkmate";
    return true;
}



class ThreatmateAnalyzer : public RootAnalyzer
{
public:
  bool match(const NumEffectState& src, const vector<Move>& moves,
	     int last_move,
	     std::string& japanese_euc, std::string& english);
};
bool 
ThreatmateAnalyzer::match(const NumEffectState& src, const vector<Move>& moves,
			  int last_move,
			  std::string& japanese_euc, std::string& english)
{
  std::ostringstream ret, ret_en;
  if (src.inCheck())
    return false;

  NumEffectState s(src);
  DualDfpn dfpn;
  s.changeTurn();
  Move threatmate_move;
  const bool threatmate
    = dfpn.isWinningState(checkmate_limit, s, HashKey(s), PathEncoding(s.getTurn()),
			  threatmate_move, Move::PASS(alt(s.getTurn())));
  if (! threatmate)
    return false;

  ret << record::ki2::show(threatmate_move, s) << "(以下)の詰めろ";
  ret_en << "threatmate (" << record::psn::showXP(threatmate_move) << ")";
  japanese_euc = ret.str();
  english = ret_en.str();
  return true;
}


class CheckmateForCapture : public RootAnalyzer
{
public:
  bool match(const NumEffectState& src, const vector<Move>& moves,
	     int last_move,
	     std::string& japanese_euc, std::string& english);
};

bool CheckmateForCapture::match(const NumEffectState& src, const vector<Move>& history,
			       int last_move,
			       std::string& japanese_euc, std::string& english)
{
    if (last_move < 0)
	return false;
    const Position last_to = history[last_move].to();
    if (! src.hasEffectBy(src.getTurn(), last_to))
	return false;
    MoveVector all, moves;
    LegalMoves::generate(src, all);
    for (size_t i=0; i<all.size(); ++i)
	if (all[i].to() == last_to)
	    moves.push_back(all[i]);
    if (moves.empty())
	return false;
    int safe_count = 0, checkmate_count = 0;
    for (size_t i=0; i<moves.size(); ++i) 
    {
	DualDfpn dfpn;
	NumEffectState s(src);
	ApplyMoveOfTurn::doMove(s, moves[i]);
	Move checkmate_move;
	const bool checkmate
	    = dfpn.isWinningState(checkmate_limit, s, HashKey(s), PathEncoding(s.getTurn()),
				  checkmate_move, moves[i]);
	if (checkmate)
	    ++checkmate_count;
	else
	    ++safe_count;
    }
    if (checkmate_count == 0)
	return false;
    if (safe_count == 0) 
    {
	japanese_euc = "取ると詰む";
	english = ((src.getTurn() == BLACK) ? "Sente" : "Gote");
	english += " cannot capture this piece.";
	return true;
    }
    japanese_euc = "取り方によっては詰がある";
    english = ((src.getTurn() == BLACK) ? "Sente" : "Gote");
    english += " is in danger.";
    return true;
}

class CheckmateForEscape : public RootAnalyzer
{
public:
  bool match(const NumEffectState& src, const vector<Move>& moves,
	     int last_move,
	     std::string& japanese_euc, std::string& english);
};

bool CheckmateForEscape::match(const NumEffectState& src, const vector<Move>& history,
			       int last_move,
			       std::string& japanese_euc, std::string& english)
{
    if (last_move < 0)
	return false;
    const Position last_to = history[last_move].to();
    if (! src.inCheck() || src.hasEffectBy(src.getTurn(), last_to)) // 取れない王手
	return false;
    MoveVector moves;
    LegalMoves::generate(src, moves);
    if (moves.empty())
	return false;
    int safe_count = 0, checkmate_count = 0;
    for (size_t i=0; i<moves.size(); ++i) 
    {
	DualDfpn dfpn;
	NumEffectState s(src);
	ApplyMoveOfTurn::doMove(s, moves[i]);
	Move checkmate_move;
	const bool checkmate
	    = dfpn.isWinningState(checkmate_limit, s, HashKey(s), PathEncoding(s.getTurn()),
				  checkmate_move, moves[i]);
	if (checkmate)
	    ++checkmate_count;
	else
	    ++safe_count;
    }
    if (checkmate_count == 0)
	return false;
    if (safe_count == 0) 
    {
	japanese_euc = "詰み";
	english += "checkmate";
	return true;
    }
    japanese_euc = "応手によっては詰がある";
    english = ((src.getTurn() == BLACK) ? "Sente" : "Gote");
    english += " is in danger.";
    return true;
}

class ThreatmateIfMorePieces : public RootAnalyzer
{
public:
  bool match(const NumEffectState& src, const vector<Move>& moves,
	     int last_move,
	     std::string& japanese_euc, std::string& english);
};

bool ThreatmateIfMorePieces::match(const NumEffectState& src, const vector<Move>& history,
				   int last_move,
				   std::string& japanese_euc, std::string& english)
{
    if (last_move < 0)
	return false;
    if (src.inCheck())
	return false;

    vector<Ptype> hand_ptype, board_ptype;
    const PieceMask effected_pieces = src.effectedMask(alt(src.getTurn())) & src.getOnBoardMask(src.getTurn());
    for (size_t i=0; i<PieceStand::order.size(); ++i) 
    {
	const Ptype ptype = PieceStand::order[i];
	DualDfpn dfpn;
	if (src.hasPieceOnStand(src.getTurn(), ptype))
	{
	    NumEffectState s(src.emulateHandPiece(src.getTurn(), alt(src.getTurn()), ptype));
	    s.changeTurn();
	
	    Move hand_move;
	    const bool threatmate
		= dfpn.isWinningState(checkmate_limit, s, HashKey(s), PathEncoding(s.getTurn()),
				      hand_move, Move::PASS(alt(s.getTurn())));
	    if (threatmate)
		hand_ptype.push_back(ptype);
	    continue;
	}
	mask_t m = effected_pieces.getMask(Ptype_Table.getIndex(ptype))
	    & Ptype_Table.getMaskLow(ptype);
	if (! m.any()) 
	    continue;

	const Piece p = src.getPieceOf(m.takeOneBit());
	assert(p.isOnBoard());
	assert(unpromote(p.ptype()) == ptype);
	NumEffectState s(src.emulateCapture(p, alt(src.getTurn())));
	if (s.inCheck() || s.inCheck(alt(s.getTurn())))
	    continue;
	s.changeTurn();
	    
	Move board_move;
	const bool threatmate
	    = dfpn.isWinningState(checkmate_limit, s, HashKey(s), PathEncoding(s.getTurn()),
				  board_move, Move::PASS(alt(s.getTurn())));
	if (threatmate)
	    board_ptype.push_back(ptype);
    }

    if (hand_ptype.empty() && board_ptype.empty())
	return false;

    using namespace osl::record;
    if (! hand_ptype.empty())
    {
	japanese_euc = "持駒から";
	for (size_t i=0; i<hand_ptype.size(); ++i)
	    japanese_euc += ki2::show(hand_ptype[i]);
	if (hand_ptype.size() > 1)
	    japanese_euc += "のいずれか";
	japanese_euc += "を渡すと";
	japanese_euc += (src.getTurn() == BLACK) ? K_BLACK : K_WHITE;
	japanese_euc += K_KING + "に詰が発生. ";
    }
    if (! board_ptype.empty())
    {
	japanese_euc = "盤上の";
	for (size_t i=0; i<board_ptype.size(); ++i)
	    japanese_euc += ki2::show(board_ptype[i]);
	if (board_ptype.size() > 1)
	    japanese_euc += "のいずれか";
	japanese_euc += "を取られると";
	japanese_euc += (src.getTurn() == BLACK) ? K_BLACK : K_WHITE;
	japanese_euc += K_KING + "に詰が発生. ";
    }
    english = "...";
    return true;
}


boost::ptr_vector<RootAnalyzer> analyzers;

bool match(const osl::NumEffectState& src, const osl::vector<osl::Move>& moves,
	   int last_move,
	   std::string& japanese_euc, std::string& english)
{
    static bool initialized = false;
    if (! initialized) {
	analyzers.push_back(new CheckmateAnalyzer);
	analyzers.push_back(new CheckmateForCapture);
	analyzers.push_back(new ThreatmateAnalyzer);
	analyzers.push_back(new CheckmateForEscape);
	analyzers.push_back(new ThreatmateIfMorePieces);
	initialized = true;
    }
    for (size_t i=0; i<analyzers.size(); ++i)
	if (analyzers[i].match(src, moves, last_move, japanese_euc, english))
	    return true;
    return false;
}

