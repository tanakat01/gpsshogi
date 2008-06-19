#include "eval/progress.h"
#include "eval/pieceStand.h"
#include "eval/pin.h"
#include "eval/piecePair.h"
#include "eval/mobility.h"
#include "eval/piecePair.h"
#include "eval/kingEval.h"
#include "eval/minorPiece.h"

#include "osl/progress/effect5x3.h"
#include "osl/progress/effect5x3d.h"
#include "osl/checkmate/king8Info.h"
#include "osl/stl/stack.h"

#include <iomanip>
#include <fstream>
#include <iostream>

namespace gpsshogi
{
  class PieceEvalComponent : public EvalComponent
  {
  private:
    PieceEval piece_eval;
  public:
    PieceEvalComponent() : EvalComponent(osl::PTYPE_SIZE) {
    }
    int eval(const NumEffectState& state) const {
      return piece_eval.eval(state);
    }
    void features(const NumEffectState& state, double& value,
		  vector<std::pair<int, double> >& diffs, int offset) const {
      piece_eval.features(state, value, diffs, offset);
    }
    int value(size_t index) const { return piece_eval.value(index); }
    void add(int index, int delta) { piece_eval.add(index, delta); }
    void setWeightScale(const double *w, const double& scale) {
      piece_eval.setWeightScale(w, scale);
    }
    size_t dimension() const { return piece_eval.dimension(); }
    size_t maxActive() const { return piece_eval.maxActive(); }
    void saveWeight(double*w) const { piece_eval.saveWeight(w); }
    void setRandom() { piece_eval.setRandom(); }
    int evalWithUpdate(const NumEffectState& state,
		       Move moved, int last_value) const {
      return last_value + piece_eval.diff(moved);
    }
    void showSummary(std::ostream& os) const {
      piece_eval.showSummary(os);
    }
    void showAll(std::ostream& os) const {
      piece_eval.showAll(os);
    }
    int pieceValue(const NumEffectState& state, Piece p) const {
      return piece_eval.pieceValue(state, p);
    }
    bool hasPieceValue() const {
      return piece_eval.hasPieceValue();
    }
    void showEvalSummary(const NumEffectState& state) const {
      piece_eval.showEvalSummary(state);
    }
    const std::string name() const { return "PieceEvalComponent"; };
  };
}



void gpsshogi::
ProgressRichEvalBase::addFinished()
{
  dim = max_active = 0;
  for (size_t i = 0; i < all.size(); ++i)
  {
    dim += all[i].dimension();
    max_active += all[i].maxActive();
  }
  for (size_t i = 0; i < opening.size(); ++i)
  {
    dim += opening[i].dimension();
    max_active += opening[i].maxActive();
  }
  for (size_t i = 0; i < endgame.size(); ++i)
  {
    dim += endgame[i].dimension();
    max_active += endgame[i].maxActive();
  }
}

gpsshogi::
ProgressRichEvalBase::ProgressRichEvalBase()
{
}

gpsshogi::
ProgressRichEvalBase::~ProgressRichEvalBase()
{
}

size_t gpsshogi::
ProgressRichEvalBase::maxActive() const
{
  return max_active;
}

class gpsshogi::ProgressRichEvalBase::Stack : public EvalValueStack
{
  const ProgressRichEvalBase *eval;
  enum { OthersLimit = 16 };
  struct Entry
  {
    int sum;
    CArray<int,OthersLimit> all;
    CArray<int,OthersLimit> opening;
    CArray<int,OthersLimit> endgame;
    Entry() : sum(0) {}
  };
  osl::stack<Entry> values;
public:  
  Stack(ProgressRichEvalBase *ev, const NumEffectState& state) : eval(ev) { 
    assert((int)eval->all.size() <= OthersLimit);
    assert((int)eval->opening.size() <= OthersLimit);
    assert((int)eval->endgame.size() <= OthersLimit);
    Entry e;
    e.sum = 0;
    osl::progress::Effect5x3 progress(state);
    for (size_t i=0; i<eval->all.size(); ++i) {
      e.all[i] = eval->all[i].eval(state);
      e.sum += e.all[i] * 16;
    }
    for (size_t i=0; i<eval->opening.size(); ++i) {
      e.opening[i] = eval->opening[i].eval(state);
      e.sum += e.opening[i] * (16 - progress.progress16().value());
    }
    for (size_t i=0; i<eval->endgame.size(); ++i) {
      e.endgame[i] = eval->endgame[i].eval(state);
      e.sum += e.endgame[i] * progress.progress16().value();
    }
    values.push(e);
  }
  void push(const NumEffectState& new_state, Move moved)
  {
    Entry e = values.top();
    e.sum = 0;
    osl::progress::Effect5x3 progress(new_state);
    for (size_t i=0; i<eval->all.size(); ++i) {
      e.all[i] =
	eval->all[i].evalWithUpdate(new_state, moved, e.all[i]);
      e.sum += e.all[i] * 16;
    }
    for (size_t i=0; i<eval->opening.size(); ++i) {
      e.opening[i] =
	eval->opening[i].evalWithUpdate(new_state, moved, e.opening[i]);
      e.sum += e.opening[i] * (16 - progress.progress16().value());
    }
    for (size_t i=0; i<eval->endgame.size(); ++i) {
      e.endgame[i] =
	eval->endgame[i].evalWithUpdate(new_state, moved, e.endgame[i]);
      e.sum += e.endgame[i] * progress.progress16().value();
    }
    values.push(e);
  }
  void pop() { assert(! values.empty()); values.pop(); }
  int value() const { assert(! values.empty()); return values.top().sum; }
};

gpsshogi::EvalValueStack * gpsshogi::
ProgressRichEvalBase::newStack(const NumEffectState& state)
{
  return new Stack(this, state);
}

int gpsshogi::
ProgressRichEvalBase::pawnValue() const
{
  return 128.0*16;
}

int gpsshogi::
ProgressRichEvalBase::eval(const NumEffectState& state) const
{
  int sum = 0;
  osl::progress::Effect5x3 progress(state);
  for (size_t i=0; i<all.size(); ++i) {
    const int value = all[i].eval(state) * 16;
    sum += value;
  }
  for (size_t i=0; i<opening.size(); ++i) {
    const int value = opening[i].eval(state) * (16 - progress.progress16().value());
    sum += value;
  }
  for (size_t i=0; i<endgame.size(); ++i) {
    const int value = endgame[i].eval(state) * progress.progress16().value();
    sum += value;
  }
  return sum;
}

bool gpsshogi::
ProgressRichEvalBase::load(const char *filename)
{
  boost::scoped_array<double> values(new double[dimension()]);
  std::ifstream is(filename);
  for (size_t i=0; i<dimension(); ++i)
    is >> values[i];
  setWeight(&values[0]);
  return is;
}

void gpsshogi::
ProgressRichEvalBase::save(const char *filename) const
{
  std::ofstream os(filename);
  for (size_t i=0; i<all.size(); ++i) {
    for (size_t j=0; j<all[i].dimension(); ++j)
      os << all[i].value(j) << std::endl;
  }
  for (size_t i=0; i<opening.size(); ++i) {
    for (size_t j=0; j<opening[i].dimension(); ++j)
      os << opening[i].value(j) << std::endl;
  }
  for (size_t i=0; i<endgame.size(); ++i) {
    for (size_t j=0; j<endgame[i].dimension(); ++j)
      os << endgame[i].value(j) << std::endl;
  }
  std::string f = filename;
  std::cerr << f << " " << f.find(".txt") << " " << f.substr(0, f.find(".txt")) + "-info.txt" << std::endl;
  
  if (f.find(".txt") != f.npos) {
    f = f.substr(0, f.find(".txt")) + "-info.txt";
    std::ofstream os(f.c_str());

    const time_t now = time(0);
    char ctime_buf[64];
    os << "# generated " << ctime_r(&now, ctime_buf);
    os << "#* all" << std::endl;
    for (size_t i=0; i<all.size(); ++i) 
      os << all[i].name() << " " << all[i].dimension() << std::endl;
    os << "#* opening" << std::endl;
    for (size_t i=0; i<opening.size(); ++i) 
      os << opening[i].name() << " " << opening[i].dimension() << std::endl;
    os << "#* endgame" << std::endl;
    for (size_t i=0; i<endgame.size(); ++i) 
      os << endgame[i].name() << " " << endgame[i].dimension() << std::endl;
  }
}

void gpsshogi::
ProgressRichEvalBase::setWeight(const double *w)
{
  double pawn = 1.0;
  // assuming we have PieceEval
  pawn = 128.0/w[PAWN];
  int dim = 0;
  for (size_t i=0; i<all.size(); ++i) {
    all[i].setWeightScale(&w[0]+dim, pawn);
    dim += all[i].dimension();
  }
  for (size_t i=0; i<opening.size(); ++i) {
    opening[i].setWeightScale(&w[0]+dim, pawn);
    dim += opening[i].dimension();
  }
  for (size_t i=0; i<endgame.size(); ++i) {
    endgame[i].setWeightScale(&w[0]+dim, pawn);
    dim += endgame[i].dimension();
  }
}

void gpsshogi::
ProgressRichEvalBase::saveWeight(double *w) const
{
  int dim = 0;
  for (size_t i=0; i<all.size(); ++i) {
    all[i].saveWeight(&w[0]+dim);
    dim += all[i].dimension();
  }
  for (size_t i=0; i<opening.size(); ++i) {
    opening[i].saveWeight(&w[0]+dim);
    dim += opening[i].dimension();
  }
  for (size_t i=0; i<endgame.size(); ++i) {
    endgame[i].saveWeight(&w[0]+dim);
    dim += endgame[i].dimension();
  }
}

void gpsshogi::
ProgressRichEvalBase::features(const NumEffectState& state, double& value,
			   vector<std::pair<int, double> >& out,
			   int offset) const
{
  osl::progress::Effect5x3 progress(state);
  int dim = 0;
  for (size_t i=0; i<all.size(); ++i) {
    double his_value = 0.0;
    all[i].features(state, his_value, out, offset+dim);
    value += his_value * 16;
    dim += all[i].dimension();
  }
  size_t start = out.size();
  for (size_t i = 0; i < start; ++i) {
    out[i].second *= 16;
  }
  for (size_t i=0; i<opening.size(); ++i) {
    double his_value = 0.0;
    opening[i].features(state, his_value, out, offset+dim);
    value += his_value * (16 - progress.progress16().value());
    dim += opening[i].dimension();
  }
  for (size_t i = start; i < out.size(); ++i) {
    out[i].second *= (16.0 - progress.progress16().value());
  }
  start = out.size();
  for (size_t i=0; i<endgame.size(); ++i) {
    double his_value = 0.0;
    endgame[i].features(state, his_value, out, offset+dim);
    value += his_value * progress.progress16().value();
    dim += endgame[i].dimension();
  }
  for (size_t i = start; i < out.size(); ++i) {
    out[i].second *= progress.progress16().value();
  }
}

void gpsshogi::
ProgressRichEvalBase::showSummary(std::ostream& os) const
{
  for (size_t i=0; i<all.size(); ++i)
    all[i].showSummary(os);
  for (size_t i=0; i<opening.size(); ++i)
    opening[i].showSummary(os);
  for (size_t i=0; i<endgame.size(); ++i)
    endgame[i].showSummary(os);
}

void gpsshogi::
ProgressRichEvalBase::showAll(std::ostream& os) const
{
  for (size_t i=0; i<all.size(); ++i)
    all[i].showAll(os);
  for (size_t i=0; i<opening.size(); ++i)
    opening[i].showAll(os);
  for (size_t i=0; i<endgame.size(); ++i)
    endgame[i].showAll(os);
}

void gpsshogi::
ProgressRichEvalBase::setRandom()
{
  for (size_t i=0; i<all.size(); ++i)
    all[i].setRandom();
  for (size_t i=0; i<opening.size(); ++i)
    opening[i].setRandom();
  for (size_t i=0; i<endgame.size(); ++i)
    endgame[i].setRandom();
}

int gpsshogi::
ProgressRichEvalBase::pieceValue(const NumEffectState& state, Piece p) const
{
  int sum = 0;
  for (size_t i=0; i<all.size(); ++i)
    sum += all[i].pieceValue(state, p);
  for (size_t i=0; i<opening.size(); ++i)
    sum += opening[i].pieceValue(state, p);
  for (size_t i=0; i<endgame.size(); ++i)
    sum += endgame[i].pieceValue(state, p);
  return sum;
}

bool gpsshogi::
ProgressRichEvalBase::hasPieceValue() const
{
  return true;
}

void gpsshogi::
ProgressRichEvalBase::showEvalSummary(const NumEffectState& state) const
{
  for (int y=1; y<=9; ++y) {
    for (int x=9; x>=1; --x) {
      const Position position(x,y);
      const Piece piece = state.getPieceOnBoard(position);
      if (piece.isPiece())
	std::cerr << std::setw(4) << pieceValue(state, piece);
      else
	std::cerr << "    ";
    }
    std::cerr << "\n";
  }
}



gpsshogi::
ProgressRichEval::ProgressRichEval(int richness)
{
  if (richness == 0)
  {
    all.push_back(new PieceEvalComponent);
    all.push_back(new King25EffectY);
    all.push_back(new King25EffectY(false));
  }
  else if (richness == 1)
  {
    all.push_back(new PieceEvalComponent);
    endgame.push_back(new ProgressBonus);
    endgame.push_back(new SimpleAttackKing);
    endgame.push_back(new SimpleAttackKing(false));
    endgame.push_back(new SimplePieceStand);
  }
  else if (richness == 2)
  {
    opening.push_back(new PieceEvalComponent);
    opening.push_back(new PiecePair);    
    opening.push_back(new KingArea);
    endgame.push_back(new PieceEvalComponent);
    opening.push_back(new PiecePair);    
    opening.push_back(new KingArea);
    endgame.push_back(new ProgressBonus);
    endgame.push_back(new SimpleAttackKing);
    endgame.push_back(new SimpleAttackKing(false));
    endgame.push_back(new SimplePieceStand);
  }
  else
  {
//    all.push_back(new PieceEvalComponent);
    all.push_back(new PieceKingRelative);
  }

  addFinished();
}

gpsshogi::
ProgressRichEval::~ProgressRichEval()
{
}

gpsshogi::
ProgressKingTable::ProgressKingTable()
  : ProgressRichEvalBase()
{
  all.push_back(new PieceEvalComponent);
  all.push_back(new PieceStand);
  all.push_back(new PiecePair);
  all.push_back(new RookMobility);
  all.push_back(new BishopMobility);
  all.push_back(new LanceMobility);
  all.push_back(new King25Effect);
  all.push_back(new King25Effect(false));
  opening.push_back(new PieceKingRelative);
  opening.push_back(new PieceKingRelative(false));
  endgame.push_back(new ProgressBonus);
  endgame.push_back(new PieceKingRelative);
  endgame.push_back(new PieceKingRelative(false));
  endgame.push_back(new Pin);
  endgame.push_back(new King8EffectEmptyPosition);
  endgame.push_back(new King8EffectDefensePosition);
  addFinished();
}

gpsshogi::
KProgressRichEval::KProgressRichEval(int richness)
{
  opening.push_back(new PieceEvalComponent);
  if (richness) {
    opening.push_back(new PieceStand);
    opening.push_back(new Pin);
    opening.push_back(new PiecePair);    
    opening.push_back(new KingArea);
  }
  endgame.push_back(new PieceEvalComponent);
  if (richness) {
    endgame.push_back(new PieceStand);
    endgame.push_back(new Pin);
    endgame.push_back(new PiecePair);    
    endgame.push_back(new KingArea);
  }
  endgame.push_back(new ProgressBonus);

  addFinished();
}

gpsshogi::
KProgressRichEval::~KProgressRichEval()
{
}


int gpsshogi::ProgressBonus::effectValue(
  const osl::state::NumEffectState &state) const
{
  osl::progress::Effect5x3 progress(state);
  osl::progress::Effect5x3d defense(state);

  return (progress.progress16bonus(osl::WHITE).value() * 2 - defense.progress16(osl::WHITE).value() - progress.progress16bonus(osl::BLACK).value() * 2 + defense.progress16(osl::BLACK).value()) / 2/* * progress.progress16().value() / 16*/;
}
int gpsshogi::ProgressBonus::eval(
  const osl::state::NumEffectState &state) const
{
  return value(0) * effectValue(state);
}

void gpsshogi::ProgressBonus::features(
  const osl::state::NumEffectState &state, double& value,
	      osl::stl::vector<std::pair<int, double> >&diffs,
	      int offset) const
{
  const int effect = effectValue(state);
  value = effect * this->value(0);
  diffs.push_back(std::make_pair(offset, effect));
}

void gpsshogi::ProgressBonus::showSummary(std::ostream &os) const
{
  os << "Progress Bonus " << value(0) << std::endl;
}


template <int DIM, bool is_x>
int gpsshogi::PieceKingRelativeAbsBase<DIM, is_x>::eval(
  const NumEffectState &state) const
{
  int result = 0;
  for (int i = 0; i < osl::Piece::SIZE; ++i)
  {
    const osl::Piece piece = state.getPieceOf(i);
    if (piece.ptype() == osl::KING || !piece.isOnBoard())
      continue;
    result += this->value(index(state, piece)) *
      (piece.owner() == BLACK ? 1 : -1);
  }
  return result;
}

template <int DIM, bool is_x>
int gpsshogi::PieceKingRelativeAbsBase<DIM, is_x>::evalWithUpdate(
  const osl::state::NumEffectState &state,
  osl::Move moved, int last_value) const
{
  if (moved.ptype() == osl::KING)
  {
    return eval(state);
  }
  if (moved.isDrop())
  {
    return last_value + value(index(state, moved.ptypeO(), moved.to())) *
      (moved.player() == BLACK ? 1 : -1);
  }
  int result = last_value;
  Ptype captured = moved.capturePtype();
  if (captured != PTYPE_EMPTY)
  {
    result += value(index(state, moved.capturePtypeO(), moved.to())) *
      (moved.player() == BLACK ? 1 : -1);
  }
  result -= value(index(state, moved.oldPtypeO(), moved.from())) *
    (moved.player() == BLACK ? 1 : -1);
  result += value(index(state, moved.ptypeO(), moved.to())) *
    (moved.player() == BLACK ? 1 : -1);
  return result;
}

template <int DIM, bool is_x>
void gpsshogi::
PieceKingRelativeAbsBase<DIM, is_x>::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  CArray<int, DIM> feature_count;
  feature_count.fill(0);
  for (int i = 0; i < osl::Piece::SIZE; ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.ptype() == KING || !piece.isOnBoard())
      continue;
    const int idx = index(state, piece);
    feature_count[idx] += (piece.owner() == BLACK ? 1 : -1);
  }
  for (size_t i = 0; i < feature_count.size(); ++i)
  {
    if (feature_count[i] != 0)
    {
      diffs.push_back(std::make_pair(offset + i, feature_count[i]));
      value += this->value(i) * feature_count[i];
    }
  }
}

template <int DIM, bool is_x>
int gpsshogi::PieceKingRelativeAbsBase<DIM, is_x>::index(
  const NumEffectState &state,
  const PtypeO ptypeO,
  const Position position) const
{
  if (is_x)
  {
    // [PTYPE][KING_X (1-5)][X(1-9)][REL_Y(-8-+8)]
    const Player player = getOwner(ptypeO);
    const Position king =
      state.getKingPosition(is_attack ? alt(player) : player);
    const int y = (player == osl::BLACK ? (king.y() - position.y()) : (position.y() - king.y()));
    int normalized_king_x, normalized_piece_x;
    if (king.x() < 5 || (king.x() == 5 && player == BLACK))
    {
      normalized_king_x = king.x();
      normalized_piece_x = position.x();
    }
    else
    {
      normalized_king_x = 10 - king.x();
      normalized_piece_x = 10 - position.x();
    }
    return (getPtype(ptypeO) - PTYPE_PIECE_MIN) * 5 * 9 * 17 +
      (normalized_king_x - 1) * 9 * 17 +
      (normalized_piece_x - 1) * 17 +
      y + 8;
  }
  else
  {
    // [PTYPE][KING_Y(1-9)][Y(1-9)][REL_X(-8-+8)]
    const Player player = getOwner(ptypeO);
    const Position king =
      state.getKingPosition(is_attack ? alt(player) : player);
    const int x = (player == osl::BLACK ? (king.x() - position.x()) : (position.x() - king.x()));
    const int king_y = (player == osl::BLACK ? king.y() : 10 - king.y());
    const int piece_y =
      (player == osl::BLACK ? position.y() : 10 - position.y());

    return (getPtype(ptypeO) - PTYPE_PIECE_MIN) * 9 * 9 * 17 +
      (king_y - 1) * 9 * 17 +
      (piece_y - 1) * 17 +
      x + 8;
  }
}



int gpsshogi::SimpleAttackKing::distanceIndex(const osl::Position king,
					      const osl::Position pos) const
{
  return std::max(std::abs(king.x() - pos.x()),
		  std::abs(king.y() - pos.y())) - 1;
}

int gpsshogi::SimpleAttackKing::index(const osl::Ptype ptype,
				      int distanceIndex) const
{
  return (ptype - osl::PTYPE_PIECE_MIN) * 8  + distanceIndex;
}

int gpsshogi::SimpleAttackKing::index(const osl::Position king,
				      const osl::Position pos,
				      const osl::Ptype ptype) const
{
  return index(ptype, distanceIndex(king, pos));
}

int gpsshogi::SimpleAttackKing::pieceValue(
  const osl::state::NumEffectState &state,
  const osl::Piece piece) const
{
  const osl::Player p = is_attack ? osl::alt(piece.owner()) : piece.owner();
  osl::Position king = state.getKingPosition(p);
  const int i = index(king, piece.position(), piece.ptype());
  const int value = this->value(i);
  if (piece.owner() == osl::BLACK)
    return value;
  else
    return -value;
}

int gpsshogi::SimpleAttackKing::eval(
  const osl::state::NumEffectState &state) const
{
  int result = 0;
  for (int i = 0; i < osl::Piece::SIZE; ++i)
  {
    const osl::Piece piece = state.getPieceOf(i);
    if (piece.ptype() == osl::KING || !piece.isOnBoard())
      continue;
    result += pieceValue(state, piece);
  }
  return result;
}

int gpsshogi::SimpleAttackKing::evalWithUpdate(
  const osl::state::NumEffectState &state, osl::Move moved,
  int last_value) const
{
  if (moved.ptype() == osl::KING)
  {
    return eval(state);
  }
  const osl::Player p = is_attack ? osl::alt(moved.player()) : moved.player();
  const osl::Position king = state.getKingPosition(p);

  if (moved.isDrop())
  {
    return last_value + value(index(king, moved.to(), moved.ptype())) * (moved.player() == osl::BLACK ? 1 : -1);
  }
  int result = last_value;
  if (osl::isPiece(moved.capturePtype()))
  {
    result += value(index(state.getKingPosition(osl::alt(p)), moved.to(), moved.capturePtype())) * (moved.player() == osl::BLACK ? 1 : -1);
  }
  result -= value(index(king, moved.from(), moved.oldPtype())) * (moved.player() == osl::BLACK ? 1 : -1);
  result += value(index(king, moved.to(), moved.ptype())) * (moved.player() == osl::BLACK ? 1 : -1);

  return result;
}

void gpsshogi::SimpleAttackKing::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  for (int i = osl::PTYPE_PIECE_MIN; i <= osl::PTYPE_MAX; ++i)
  {
    osl::misc::CArray<int, 8> distance;
    distance.fill(0);
    osl::Ptype ptype = static_cast<osl::Ptype>(i);
    if (ptype == osl::KING)
      continue;
    for (int j = osl::Ptype_Table.getIndexMin(osl::unpromote(ptype));
	 j < Ptype_Table.getIndexLimit(osl::unpromote(ptype)); ++j)
    {
      const osl::Piece piece = state.getPieceOf(j);
      if (piece.ptype() != ptype || !piece.isOnBoard())
	continue;
      const osl::Player p = is_attack ? osl::alt(piece.owner()) : piece.owner();
      distance[distanceIndex(state.getKingPosition(p),
			     piece.position())] +=
	(piece.owner() == osl::BLACK) ? 1 : -1;
    }

    for (size_t j = 0; j < distance.size(); ++j)
    {
      if (distance[j] != 0)
      {
	const int k = index(ptype, j);
	diffs.push_back(std::make_pair(offset + k,
				       distance[j]));
	value += this->value(k) * distance[j];
      }
    }
  }
}

void gpsshogi::SimpleAttackKing::showSummary(std::ostream &os) const
{
  os << "SA done " << std::endl;
}

void gpsshogi::SimpleAttackKing::showAll(std::ostream &os) const
{
  for (int i = osl::PTYPE_PIECE_MIN; i <= osl::PTYPE_MAX; ++i) {
    osl::Ptype ptype = static_cast<osl::Ptype>(i);
    os << ptype << std::endl;
    for (int j = 0; j < 8; ++j) {
      os << std::setw(4) << value(index(ptype, j));
    }
    os << std::endl;
  }
}

const std::string gpsshogi::SimpleAttackKing::name() const
{
  return std::string("SimpleAttackKing") + ((is_attack) ? "1" : "0");
}



int gpsshogi::PieceKingRelativeBase::pieceValue(
  const osl::state::NumEffectState &state,
  const osl::Piece piece) const
{
  const osl::Player p = is_attack ? osl::alt(piece.owner()) : piece.owner();
  osl::Position king = state.getKingPosition(p);
  const int i = index(piece.owner(), king, piece.position(), piece.ptype());
  const int value = this->value(i);
  if (piece.owner() == osl::BLACK)
    return value;
  else
    return -value;
}

int gpsshogi::PieceKingRelativeBase::eval(
  const osl::state::NumEffectState &state) const
{
  int result = 0;
  for (int i = 0; i < osl::Piece::SIZE; ++i)
  {
    const osl::Piece piece = state.getPieceOf(i);
    if (piece.ptype() == osl::KING || !piece.isOnBoard())
      continue;
    result += pieceValue(state, piece);
  }
  return result;
}

int gpsshogi::PieceKingRelativeBase::evalWithUpdate(
  const osl::state::NumEffectState &state, osl::Move moved,
  int last_value) const
{
  if (moved.ptype() == osl::KING)
  {
    return eval(state);
  }
  const osl::Player p = is_attack ? osl::alt(moved.player()) : moved.player();
  const osl::Position king = state.getKingPosition(p);

  if (moved.isDrop())
  {
    return last_value + value(index(moved.player(), king, moved.to(), moved.ptype())) * (moved.player() == osl::BLACK ? 1 : -1);
  }
  int result = last_value;
  if (osl::isPiece(moved.capturePtype()))
  {
    result += value(index(osl::alt(moved.player()), state.getKingPosition(osl::alt(p)), moved.to(), moved.capturePtype())) * (moved.player() == osl::BLACK ? 1 : -1);
  }
  result -= value(index(moved.player(), king, moved.from(), moved.oldPtype())) * (moved.player() == osl::BLACK ? 1 : -1);
  result += value(index(moved.player(), king, moved.to(), moved.ptype())) * (moved.player() == osl::BLACK ? 1 : -1);

  return result;
}

void gpsshogi::PieceKingRelativeBase::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  for (int i = osl::PTYPE_PIECE_MIN; i <= osl::PTYPE_MAX; ++i)
  {
    // TODO: generalize this.
    osl::misc::CArray<int, 17 * 9> distance;
    distance.fill(0);
    osl::Ptype ptype = static_cast<osl::Ptype>(i);
    if (ptype == osl::KING)
      continue;
    for (int j = osl::Ptype_Table.getIndexMin(osl::unpromote(ptype));
	 j < Ptype_Table.getIndexLimit(osl::unpromote(ptype)); ++j)
    {
      const osl::Piece piece = state.getPieceOf(j);
      if (piece.ptype() != ptype || !piece.isOnBoard())
	continue;
      const osl::Player p = is_attack ? osl::alt(piece.owner()) : piece.owner();
      distance[distanceIndex(piece.owner(),
			     state.getKingPosition(p),
			     piece.position())] +=
	(piece.owner() == osl::BLACK) ? 1 : -1;
    }

    for (size_t j = 0; j < distance.size(); ++j)
    {
      if (distance[j] != 0)
      {
	const int k = index(ptype, j);
	diffs.push_back(std::make_pair(offset + k,
				       distance[j]));
	value += this->value(k) * distance[j];
      }
    }
  }
}

void gpsshogi::PieceKingRelativeBase::showSummary(std::ostream &os) const
{
  os << "PK (" << (is_attack ? "A" : "D") << ")done " << std::endl;
}

void gpsshogi::PieceKingRelativeBase::showAll(std::ostream &os) const
{
}



int gpsshogi::PieceKingRelative::index(const osl::Ptype ptype,
			     int distanceIndex) const
{
  return (ptype - osl::PTYPE_PIECE_MIN) * 17 * 9  + distanceIndex;
}

int gpsshogi::PieceKingRelative::distanceIndex(const osl::Player player,
				     const osl::Position king,
				     const osl::Position pos) const
{
  // x is absolute (0-8), y is relative (-8-8)
  const int x = std::abs(pos.x() - king.x());
  const int y = (king.y() - pos.y()) * (player == osl::BLACK ? 1 : -1) + 8;
  return (x * 17 + y);
}

void gpsshogi::PieceKingRelative::showAll(std::ostream &os) const
{
  for (int i = osl::PTYPE_PIECE_MIN; i <= osl::PTYPE_MAX; ++i) {
    osl::Ptype ptype = static_cast<osl::Ptype>(i);
    os << ptype << std::endl;
    for (int y = 0; y <= 16; ++y)
    {
      for (int x = 0; x <= 8; ++x)
      {
	const int distance = x * 17 + y;
	os << std::setw(5) << value(index(ptype, distance));
      }
      os << std::endl;
    }
  }
}



gpsshogi::King8EffectBase::EffectState
gpsshogi::King8EffectBase::effectState(
  const NumEffectState &state,
  const Player defense,
  const Direction dir) const
{
  const Position target =
    Board_Table.nextPosition(defense,
			     state.getKingPosition(defense),
			     dir);
  if (!target.isOnBoard() ||
      !state.getPieceAt(target).isEmpty())
    return NOT_EMPTY;

  const int attack_count = state.countEffect(alt(defense), target);
  const int defense_count = state.countEffect(defense, target);

  if (attack_count == 0)
    return NO_EFFECT;
  else if (defense_count == 1)
    return MORE_EFFECT_KING_ONLY;
  else if (attack_count >= defense_count)
    return MORE_EFFECT;
  else
    return LESS_EFFECT;
}

int gpsshogi::
King8EffectBase::eval(const osl::state::NumEffectState &state) const
{
  int result = 0;
  King8Info black_king = King8Info::make(WHITE, state);
  King8Info white_king = King8Info::make(BLACK, state);
  for (int i = UL; i <= 7; ++i)
  {
    const Direction dir = static_cast<Direction>(i);
    const EffectState black_effect_state = effectState(state, BLACK, dir);
    if (black_effect_state != NOT_EMPTY && isTarget(black_king))
    {
      result -= value(index(dir, black_effect_state));
    }
    const EffectState white_effect_state = effectState(state, WHITE, dir);
    if (white_effect_state != NOT_EMPTY && isTarget(white_king))
    {
      result += value(index(dir, white_effect_state));
    }
  }

  return result;
}

void gpsshogi::
King8EffectBase::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  King8Info black_king = King8Info::make(WHITE, state);
  King8Info white_king = King8Info::make(BLACK, state);
  const bool black_is_target = isTarget(black_king);
  const bool white_is_target = isTarget(white_king);
  if (!black_is_target && !white_is_target)
    return;
  for (int i = UL; i <= 7; ++i)
  {
    const Direction dir = static_cast<Direction>(i);
    const EffectState black_effect_state = effectState(state, BLACK, dir);
    const EffectState white_effect_state = effectState(state, WHITE, dir);
    if (black_effect_state != white_effect_state ||
	black_is_target != white_is_target)
    {
      if (black_effect_state != NOT_EMPTY && black_is_target)
      {
	const int relative_index = index(dir, black_effect_state);
	value -= this->value(relative_index);
	diffs.push_back(std::make_pair(offset + relative_index, -1));
      }
      if (white_effect_state != NOT_EMPTY && white_is_target)
      {
	const int relative_index = index(dir, white_effect_state);
	value += this->value(relative_index);
	diffs.push_back(std::make_pair(offset + relative_index, 1));
      }
    }
  }
}

int gpsshogi::
King8EffectEmptyPosition::index(const Direction dir,
				EffectState state) const
{
  return dir * 4 + state;
}

void gpsshogi::King8EffectEmptyPosition::showSummary(std::ostream &os) const
{
  os << name() << std::endl;
  for (int i = UL; i <= 7; ++i)
  {
    const Direction dir = static_cast<Direction>(i);
    os << dir << " ";
    for (int j = NO_EFFECT; j <= MORE_EFFECT_KING_ONLY; ++j)
    {
      os << value(index(dir, static_cast<EffectState>(j))) << " ";
    }
    os << std::endl;
  }
}

bool::gpsshogi::King8EffectEmptyPositionDBlocked::isBlocked(
  const osl::checkmate::King8Info &info)
{
  return (info.liberty() & (DirectionTraits<DL>::mask |
			    DirectionTraits<D>::mask |
			    DirectionTraits<DR>::mask)) != 0;
}

bool::gpsshogi::King8EffectEmptyPositionUBlocked::isBlocked(
  const osl::checkmate::King8Info &info)
{
  return (info.liberty() & (DirectionTraits<UL>::mask |
			    DirectionTraits<U>::mask |
			    DirectionTraits<UR>::mask)) != 0;
}

bool::gpsshogi::King8EffectEmptyPositionLBlocked::isBlocked(
  const osl::checkmate::King8Info &info)
{
  return (info.liberty() & (DirectionTraits<UL>::mask |
			    DirectionTraits<L>::mask |
			    DirectionTraits<DL>::mask)) != 0;
}

bool::gpsshogi::King8EffectEmptyPositionRBlocked::isBlocked(
  const osl::checkmate::King8Info &info)
{
  return (info.liberty() & (DirectionTraits<UR>::mask |
			    DirectionTraits<R>::mask |
			    DirectionTraits<DR>::mask)) != 0;
}

gpsshogi::King8EffectDefensePosition::EffectState
gpsshogi::King8EffectDefensePosition::effectState(
  const NumEffectState &state,
  const Player defense,
  const Direction dir) const
{
  const Position target =
    Board_Table.nextPosition(defense,
			     state.getKingPosition(defense),
			     dir);
  if (!target.isOnBoard() ||
      !state.getPieceAt(target).isOnBoardByOwner(defense))
    return NOT_EMPTY;

  const int attack_count = state.countEffect(alt(defense), target);
  const int defense_count = state.countEffect(defense, target);

  if (attack_count == 0)
    return NO_EFFECT;
  else if (defense_count == 1 && attack_count > defense_count)
    return MORE_EFFECT_KING_ONLY;
  else if (attack_count > defense_count)
    return MORE_EFFECT;
  else
    return LESS_EFFECT;
}


void gpsshogi::King25Effect::countEffectAndPieces(
  const osl::state::NumEffectState &state,
  const osl::Player player,
  int &effect,
  int &piece) const
{
  const Position king = state.getKingPosition(is_attack ? alt(player) : player);
  const int min_x = std::max(1, king.x() - 2);
  const int max_x = std::min(9, king.x() + 2);
  const int min_y = std::max(1, king.y() - 2);
  const int max_y = std::min(9, king.y() + 2);

  PieceMask mask;
  int count = 0;
  for (int y = min_y; y <= max_y; ++y)
  {
    for (int x = min_x; x <= max_x; ++x)
    {
      const Position target(x, y);
      count += state.countEffect(player, target);
      mask = mask | state.getEffect(target);
    }
  }
  effect = std::min(255, count);
  mask = mask & state.getOnBoardMask(player);
  piece = std::min(16,  mask.countBit());
}

int gpsshogi::King25Effect::index(int effect, int piece_count) const
{
  return effect + 128 * piece_count;
}

int gpsshogi::King25Effect::eval(const osl::state::NumEffectState &state) const
{
  int black_effect, black_piece, white_effect, white_piece;
  countEffectAndPieces(state, osl::BLACK, black_effect, black_piece);
  countEffectAndPieces(state, osl::WHITE, white_effect, white_piece);
  return value(index(black_effect, black_piece)) - value(index(white_effect, white_piece));
}

void gpsshogi::King25Effect::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  int black_effect, black_piece, white_effect, white_piece;
  countEffectAndPieces(state, osl::BLACK, black_effect, black_piece);
  countEffectAndPieces(state, osl::WHITE, white_effect, white_piece);
  if (black_effect != white_effect || black_piece != white_piece)
  {
    const int black_index = index(black_effect, black_piece);
    diffs.push_back(std::make_pair(offset + black_index,
				   1));
    value += this->value(black_index);

    const int white_index = index(white_effect, white_piece);
    diffs.push_back(std::make_pair(offset + white_index,
				   -1));
    value -= this->value(white_index);
  }
}

void gpsshogi::King25Effect::showSummary(std::ostream &os) const
{
  os << "King25Effect" << (is_attack ? " A" : " D") << std::endl;
  for (int piece_count = 0; piece_count <= 16; ++piece_count)
  {
    os << piece_count << ": ";
    for (int effect_count = 0; effect_count < 128; ++effect_count)
    {
      os << value(index(effect_count, piece_count)) << " ";
    }
    os << std::endl;
  }
}


void gpsshogi::King25EffectY::countEffectAndPieces(
  const osl::state::NumEffectState &state,
  const osl::Player player,
  int &effect,
  int &piece,
  int &king_y) const
{
  const Player king_player = is_attack ? alt(player) : player;
  const Position king = state.getKingPosition(king_player);
  if (king_player == BLACK)
    king_y = king.y();
  else
    king_y = 10 - king.y();
  const int min_x = std::max(1, king.x() - 2);
  const int max_x = std::min(9, king.x() + 2);
  const int min_y = std::max(1, king.y() - 2);
  const int max_y = std::min(9, king.y() + 2);

  PieceMask mask;
  int count = 0;
  for (int y = min_y; y <= max_y; ++y)
  {
    for (int x = min_x; x <= max_x; ++x)
    {
      const Position target(x, y);
      count += state.countEffect(player, target);
      mask = mask | state.getEffect(target);
    }
  }
  effect = std::min(255, count);
  mask = mask & state.getOnBoardMask(player);
  piece = std::min(16,  mask.countBit());
}

int gpsshogi::King25EffectY::index(int king_y, int effect,
				   int piece_count) const
{
  return effect + 128 * piece_count + 128 * 17 * (king_y - 1);
}

int gpsshogi::King25EffectY::eval(const osl::state::NumEffectState &state) const
{
  int black_effect, black_piece, white_effect, white_piece;
  int king_y_to_black, king_y_to_white;
  countEffectAndPieces(state, osl::BLACK, black_effect, black_piece,
		       king_y_to_black);
  countEffectAndPieces(state, osl::WHITE, white_effect, white_piece,
		       king_y_to_white);
  return value(index(king_y_to_black, black_effect, black_piece)) -
    value(index(king_y_to_white, white_effect, white_piece));
}

void gpsshogi::King25EffectY::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  int black_effect, black_piece, white_effect, white_piece,
    king_y_to_black, king_y_to_white;
  countEffectAndPieces(state, osl::BLACK, black_effect, black_piece,
		       king_y_to_black);
  countEffectAndPieces(state, osl::WHITE, white_effect, white_piece,
		       king_y_to_white);
  if (black_effect != white_effect || black_piece != white_piece ||
      king_y_to_black != king_y_to_white)
  {
    const int black_index = index(king_y_to_black, black_effect, black_piece);
    diffs.push_back(std::make_pair(offset + black_index,
				   1));
    value += this->value(black_index);

    const int white_index = index(king_y_to_white, white_effect, white_piece);
    diffs.push_back(std::make_pair(offset + white_index,
				   -1));
    value -= this->value(white_index);
  }
}

void gpsshogi::King25EffectY::showAll(std::ostream &os) const
{
  os << "King25EffectY" << (is_attack ? " A" : " D") << std::endl;
  for (int y = 1; y <= 9; y++)
  {
    os << "Y: " << y << std::endl;
    for (int piece_count = 0; piece_count <= 16; ++piece_count)
    {
      os << piece_count << ": ";
      for (int effect_count = 0; effect_count < 128; ++effect_count)
      {
	os << value(index(y, effect_count, piece_count)) << " ";
      }
      os << std::endl;
    }
  }
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
