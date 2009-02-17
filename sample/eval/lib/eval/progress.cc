#include "eval/progress.h"
#include "eval/pieceStand.h"
#include "eval/pin.h"
#include "eval/piecePair.h"
#include "eval/mobility.h"
#include "eval/piecePair.h"
#include "eval/kingEval.h"
#include "eval/minorPiece.h"
#include "eval/majorPiece.h"
#include "eval/ptypeAttacked.h"
#include "eval/pieceEvalComponent.h"

#include "osl/progress/effect5x3.h"
#include "osl/progress/effect5x3d.h"
#include "osl/progress/experimental/testProgress.h"
#include "osl/stl/stack.h"

#include <iomanip>
#include <fstream>
#include <iostream>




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
  for (size_t i = 0; i < both.size(); ++i)
  {
    dim += both[i].dimension();
    max_active += both[i].maxActive();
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

int gpsshogi::ProgressRichEvalBase::progressMax() const
{
  return 16;
}


int gpsshogi::ProgressRichEvalBase::progress(const NumEffectState &state) const
{
  osl::progress::Effect5x3 progress(state);
  return progress.progress16().value();
}

size_t gpsshogi::
ProgressRichEvalBase::maxActive() const
{
  return max_active;
}

class gpsshogi::ProgressRichEvalBase::Stack : public EvalValueStack
{
  const ProgressRichEvalBase *eval;
  enum { OthersLimit = 64 };
  struct Entry
  {
    int sum;
    CArray<int,OthersLimit> all;
    CArray<int,OthersLimit> opening;
    CArray<int,OthersLimit> endgame;
    CArray<CArray<int, 2> ,OthersLimit> both;
    Entry() : sum(0) {}
  };
  osl::stack<Entry> values;
public:  
  Stack(ProgressRichEvalBase *ev, const NumEffectState& state) : eval(ev) { 
    assert((int)eval->all.size() <= OthersLimit);
    assert((int)eval->opening.size() <= OthersLimit);
    assert((int)eval->endgame.size() <= OthersLimit);
    assert((int)eval->both.size() <= OthersLimit);
    Entry e;
    e.sum = 0;
    for (size_t i=0; i<eval->all.size(); ++i) {
      e.all[i] = eval->all[i].eval(state);
      e.sum += e.all[i] * eval->progressMax();
    }
    const int progressValue = eval->progress(state);
    for (size_t i=0; i<eval->opening.size(); ++i) {
      e.opening[i] = eval->opening[i].eval(state);
      e.sum += e.opening[i] * (ev->progressMax() - progressValue);
    }
    for (size_t i=0; i<eval->endgame.size(); ++i) {
      e.endgame[i] = eval->endgame[i].eval(state);
      e.sum += e.endgame[i] * progressValue;
    }
    for (size_t i=0; i<eval->both.size(); ++i) {
      e.both[i] = eval->both[i].evalBoth(state);
      e.sum += e.both[i][0] * (ev->progressMax() - progressValue);
      e.sum += e.both[i][1] * progressValue;
    }
    values.push(e);
  }
  void push(const NumEffectState& new_state, Move moved)
  {
    Entry e = values.top();
    e.sum = 0;
    for (size_t i=0; i<eval->all.size(); ++i) {
      e.all[i] =
	eval->all[i].evalWithUpdate(new_state, moved, e.all[i]);
      e.sum += e.all[i] * eval->progressMax();
    }
    const int progressValue = eval->progress(new_state);
    for (size_t i=0; i<eval->opening.size(); ++i) {
      e.opening[i] =
	eval->opening[i].evalWithUpdate(new_state, moved, e.opening[i]);
      e.sum += e.opening[i] * (eval->progressMax() - progressValue);
    }
    for (size_t i=0; i<eval->endgame.size(); ++i) {
      e.endgame[i] =
	eval->endgame[i].evalWithUpdate(new_state, moved, e.endgame[i]);
      e.sum += e.endgame[i] * progressValue;
    }
    for (size_t i=0; i<eval->both.size(); ++i) {
      e.both[i] =
	eval->both[i].evalWithUpdateBoth(new_state, moved, e.both[i]);
      e.sum += e.both[i][0] * (eval->progressMax() - progressValue);
      e.sum += e.both[i][1] * progressValue;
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
  return 128.0 * progressMax();
}

int gpsshogi::
ProgressRichEvalBase::progressIndependentValue(const NumEffectState& state) const
{
  int sum = 0;
  for (size_t i=0; i<all.size(); ++i) 
  {
    int value = all[i].eval(state);
    sum += value;
  }
  return sum;
}
int gpsshogi::
ProgressRichEvalBase::openingValue(const NumEffectState& state) const
{
  int sum = 0;
  for (size_t i=0; i<opening.size(); ++i)
    sum += opening[i].eval(state);
  for (size_t i = 0; i < both.size(); ++i)
    sum += both[i].evalBoth(state)[0];
  return sum;
}
int gpsshogi::
ProgressRichEvalBase::endgameValue(const NumEffectState& state) const
{
  int sum = 0;
  for (size_t i=0; i<endgame.size(); ++i)
    sum += endgame[i].eval(state);
  for (size_t i = 0; i < both.size(); ++i)
    sum += both[i].evalBoth(state)[1];
  return sum;
}

int gpsshogi::
ProgressRichEvalBase::eval(const NumEffectState& state) const
{
  // TODO: optimize this to use "both" more effectively.
  int sum = progressIndependentValue(state) * progressMax();
  const int progressValue = progress(state);
  sum += openingValue(state) * (progressMax() - progressValue);
  sum += endgameValue(state) * progressValue;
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
  for (size_t i=0; i<both.size(); ++i) {
    for (size_t j=0; j<both[i].dimension(); ++j)
      os << both[i].value(j) << std::endl;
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
    os << "#* both" << std::endl;
    for (size_t i=0; i<both.size(); ++i) 
      os << both[i].name() << " " << both[i].dimension() << std::endl;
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
  for (size_t i=0; i<both.size(); ++i) {
    both[i].setWeightScale(&w[0]+dim, pawn);
    dim += both[i].dimension();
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
  for (size_t i=0; i<both.size(); ++i) {
    both[i].saveWeight(&w[0]+dim);
    dim += both[i].dimension();
  }
}

void gpsshogi::
ProgressRichEvalBase::features(const NumEffectState& state, double& value,
			       vector<std::pair<int, double> >& out,
			       int offset) const
{
  int dim = 0;
  for (size_t i=0; i<all.size(); ++i) {
    double his_value = 0.0;
    all[i].features(state, his_value, out, offset+dim);
    value += his_value * progressMax();
    dim += all[i].dimension();
  }
  size_t start = out.size();
  for (size_t i = 0; i < start; ++i) {
    out[i].second *= progressMax();
  }
  const int progressValue = progress(state);
  for (size_t i=0; i<opening.size(); ++i) {
    double his_value = 0.0;
    opening[i].features(state, his_value, out, offset+dim);
    value += his_value * (progressMax() - progressValue);
    dim += opening[i].dimension();
  }
  for (size_t i = start; i < out.size(); ++i) {
    out[i].second *= (progressMax() - progressValue);
  }
  start = out.size();
  for (size_t i=0; i<endgame.size(); ++i) {
    double his_value = 0.0;
    endgame[i].features(state, his_value, out, offset+dim);
    value += his_value * progressValue;
    dim += endgame[i].dimension();
  }
  for (size_t i = start; i < out.size(); ++i) {
    out[i].second *= progressValue;
  }
  start = out.size();
  for (size_t i=0; i<both.size(); ++i) {
    CArray<double, 2> his_value;
    both[i].featuresBoth(state, his_value, out, offset+dim,
			 progressValue, progressMax());
    value += his_value[0] * (progressMax() - progressValue);
    value += his_value[1] * progressValue;
    dim += both[i].dimension();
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
  for (size_t i=0; i<both.size(); ++i)
    both[i].showSummary(os);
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
  for (size_t i=0; i<both.size(); ++i)
    both[i].showAll(os);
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
  for (size_t i=0; i<both.size(); ++i)
    both[i].setRandom();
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
  for (size_t i=0; i<both.size(); ++i)
    sum += both[i].pieceValue(state, p);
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


gpsshogi::ProgressTestProgressEvalBase::ProgressTestProgressEvalBase(bool p)
  : progress_max_16(p)
{
  assert(osl::progress::experimental::TestProgress::initialized());
}

int gpsshogi::ProgressTestProgressEvalBase::progressMax() const
{
  if (progress_max_16)
    return 16;
  return osl::progress::experimental::TestProgress::maxProgress();
}

int gpsshogi::ProgressTestProgressEvalBase::progress(
  const NumEffectState &state) const
{
  osl::progress::experimental::TestProgress progress(state);
  if (progress_max_16)
    return progress.progress()*16/(1+osl::progress::experimental::TestProgress::maxProgress()); // [0:15]
  return progress.progress();
}



gpsshogi::
ProgressRichEval::ProgressRichEval(int richness)
{
  if (richness == 0)
  {
    all.push_back(new PieceEvalComponent);
    all.push_back(new ProgressBonusAttackDefense);
    all.push_back(new ProgressBonusAttackDefenseAll);
    both.push_back(new EvalComponentBoth(new KingRookBishop));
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
  all.push_back(new PiecePair);
  all.push_back(new RookMobility);
  all.push_back(new BishopMobility);
  all.push_back(new LanceMobility);
  all.push_back(new King25Effect);
  all.push_back(new King25Effect(false));
  all.push_back(new King25EffectY);
  all.push_back(new King25EffectY(false));
  opening.push_back(new PieceStand);
  opening.push_back(new PieceKingRelative);
  opening.push_back(new PieceKingRelative(false));
  opening.push_back(new Pin);
  opening.push_back(new King25EffectEach);
  opening.push_back(new PawnDrop);
  opening.push_back(new PawnDrop(false));
  opening.push_back(new NoPawnOnStand);
  opening.push_back(new GoldRetreat);
  opening.push_back(new SilverRetreat);
  opening.push_back(new KnightAdvance);
  opening.push_back(new AllMajor);
  opening.push_back(new KingXBlocked);
  opening.push_back(new KingXBlockedY);
  opening.push_back(new RookPawn);
  opening.push_back(new AllGold);
  opening.push_back(new PtypeX);
  opening.push_back(new PtypeY);
  opening.push_back(new AnagumaEmpty);
  opening.push_back(new NonPawnPieceStand);
  endgame.push_back(new PieceStand);
  endgame.push_back(new PieceKingRelative);
  endgame.push_back(new PieceKingRelative(false));
  endgame.push_back(new Pin);
  endgame.push_back(new King25EffectEach);
  endgame.push_back(new PawnDrop);
  endgame.push_back(new PawnDrop(false));
  endgame.push_back(new NoPawnOnStand);
  endgame.push_back(new GoldRetreat);
  endgame.push_back(new SilverRetreat);
  endgame.push_back(new KnightAdvance);
  endgame.push_back(new AllMajor);
  endgame.push_back(new KingXBlocked);
  endgame.push_back(new KingXBlockedY);
  endgame.push_back(new RookPawn);
  endgame.push_back(new AllGold);
  endgame.push_back(new PtypeX);
  endgame.push_back(new PtypeY);
  endgame.push_back(new AnagumaEmpty);
  endgame.push_back(new NonPawnPieceStand);
  addFinished();
}

gpsshogi::
StableTestEval::StableTestEval()
  : ProgressTestProgressEvalBase(false)
{
  all.push_back(new PieceEvalComponent);
  all.push_back(new PiecePair);
  all.push_back(new King25Effect);
  all.push_back(new King25EffectY);
  all.push_back(new ProgressBonus2);
  opening.push_back(new PieceStand);
  opening.push_back(new Pin);
  opening.push_back(new King25EffectEach);
  opening.push_back(new PawnDrop);
  opening.push_back(new PawnDrop(false));
  opening.push_back(new NoPawnOnStand);
  opening.push_back(new GoldRetreat);
  opening.push_back(new SilverRetreat);
  opening.push_back(new KnightAdvance);
  opening.push_back(new AllMajor);
  opening.push_back(new KingXBlocked);
  opening.push_back(new KingXBlockedY);
  opening.push_back(new AllGold);
  opening.push_back(new PtypeX);
  opening.push_back(new PtypeY);
  opening.push_back(new AnagumaEmpty);
  opening.push_back(new NonPawnPieceStand);
  opening.push_back(new King25Effect(false));
  opening.push_back(new King25EffectY(false));
  opening.push_back(new RookMobility);
  opening.push_back(new BishopMobility);
  opening.push_back(new LanceMobility);
  opening.push_back(new RookEffect);
  opening.push_back(new RookEffect(false));
  opening.push_back(new BishopEffect);
  opening.push_back(new BishopEffect(false));
  opening.push_back(new PawnAdvance);
  opening.push_back(new PawnDropY(false));
  opening.push_back(new PawnDropY);
  opening.push_back(new KnightCheck);
  endgame.push_back(new PieceStand);
  endgame.push_back(new Pin);
  endgame.push_back(new King25EffectEach);
  endgame.push_back(new PawnDrop);
  endgame.push_back(new PawnDrop(false));
  endgame.push_back(new NoPawnOnStand);
  endgame.push_back(new GoldRetreat);
  endgame.push_back(new SilverRetreat);
  endgame.push_back(new KnightAdvance);
  endgame.push_back(new AllMajor);
  endgame.push_back(new KingXBlocked);
  endgame.push_back(new KingXBlockedY);
  endgame.push_back(new AllGold);
  endgame.push_back(new PtypeX);
  endgame.push_back(new PtypeY);
  endgame.push_back(new AnagumaEmpty);
  endgame.push_back(new NonPawnPieceStand);
  endgame.push_back(new King25Effect(false));
  endgame.push_back(new King25EffectY(false));
  endgame.push_back(new RookMobility);
  endgame.push_back(new BishopMobility);
  endgame.push_back(new LanceMobility);
  endgame.push_back(new RookEffect);
  endgame.push_back(new RookEffect(false));
  endgame.push_back(new BishopEffect);
  endgame.push_back(new BishopEffect(false));
  endgame.push_back(new PawnAdvance);
  endgame.push_back(new PawnDropY(false));
  endgame.push_back(new PawnDropY);
  endgame.push_back(new KnightCheck);
  both.push_back(new PieceKingRelativeBoth);
  both.push_back(new EvalComponentBoth(new NonPawnPieceStandCombination));
  both.push_back(new EvalComponentBoth(new NonPawnPieceStandTurn));
  both.push_back(new King25EffectEachX);
  both.push_back(new King25EffectEachY);
  both.push_back(new EvalComponentBoth(new RookPawnY));
  both.push_back(new RookEffectPiece);
  both.push_back(new BishopEffectPiece);
  both.push_back(new EvalComponentBoth(new PieceStandY));
  both.push_back(new EvalComponentBoth(new RookEffectPieceKingRelative));
  both.push_back(new EvalComponentBoth(new BishopEffectPieceKingRelative));
  both.push_back(new EvalComponentBoth(new RookPawnYX));
  both.push_back(new EvalComponentBoth(new PawnPtypeOPtypeO));
  both.push_back(new EvalComponentBoth(new CanCheckNonPawnPieceStandCombination));
  both.push_back(new EvalComponentBoth(new PromotedMinorPieces));
  both.push_back(new EvalComponentBoth(new PieceKingRelativeNoSupport));
  both.push_back(new EvalComponentBoth(new NonPawnAttacked));
  both.push_back(new PtypeYY);
  both.push_back(new EvalComponentBoth(new PawnPtypeOPtypeOY));
  both.push_back(new EvalComponentBoth(new PawnDropX));
  both.push_back(new EvalComponentBoth(new King3Pieces));
  both.push_back(new EvalComponentBoth(new King3PiecesXY));
  both.push_back(new King25EffectEachXY);
  both.push_back(new EvalComponentBoth(new BishopHead));
  both.push_back(new EvalComponentBoth(new BishopHeadKingRelative));
  both.push_back(new EvalComponentBoth(new KnightCheckY));
  both.push_back(new EvalComponentBoth(new KnightHead));
  both.push_back(new EvalComponentBoth(new RookPromoteDefense));
  both.push_back(new EvalComponentBoth(new PawnDropPawnStand));
  both.push_back(new EvalComponentBoth(new PawnDropPawnStandX));
  both.push_back(new EvalComponentBoth(new PawnDropPawnStandY));
  both.push_back(new EvalComponentBoth(new King25Effect2));
  both.push_back(new EvalComponentBoth(new King25EffectY2));
  addFinished();
}

gpsshogi::
KProgressRichEval::KProgressRichEval(int richness)
{
  all.push_back(new PieceEvalComponent);
  if (richness) {
    opening.push_back(new SimplePieceStand);
    all.push_back(new RookMobility);
    all.push_back(new BishopMobility);
    all.push_back(new LanceMobility);
    if (richness > 1)
      all.push_back(new PiecePair);    
  }
  {
    PieceEvalComponent *p = new PieceEvalComponent;
    p->setZero();
    endgame.push_back(p);
  }
  if (richness) {
    endgame.push_back(new SimpleAttackKing);
    endgame.push_back(new SimpleAttackKing(false));
    endgame.push_back(new SimplePieceStand);
  }
  endgame.push_back(new ProgressBonus);

  addFinished();
}

gpsshogi::
KProgressRichEval::~KProgressRichEval()
{
}




gpsshogi::YProgressProgress::YProgressProgress()
  : ProgressTestProgressEvalBase(true)
{
  all.push_back(new PieceEvalComponent);
  all.push_back(new PiecePair);
  all.push_back(new King25Effect);
  all.push_back(new King25EffectY);
  all.push_back(new ProgressBonus2);
  opening.push_back(new PieceStand);
  opening.push_back(new Pin);
  opening.push_back(new King25EffectEach);
  opening.push_back(new PawnDrop);
  opening.push_back(new PawnDrop(false));
  opening.push_back(new NoPawnOnStand);
  opening.push_back(new GoldRetreat);
  opening.push_back(new SilverRetreat);
  opening.push_back(new KnightAdvance);
  opening.push_back(new AllMajor);
  opening.push_back(new KingXBlocked);
  opening.push_back(new KingXBlockedY);
  opening.push_back(new AllGold);
  opening.push_back(new PtypeX);
  opening.push_back(new PtypeY);
  opening.push_back(new AnagumaEmpty);
  opening.push_back(new NonPawnPieceStand);
  opening.push_back(new King25Effect(false));
  opening.push_back(new King25EffectY(false));
  opening.push_back(new RookMobility);
  opening.push_back(new BishopMobility);
  opening.push_back(new LanceMobility);
  opening.push_back(new RookEffect);
  opening.push_back(new RookEffect(false));
  opening.push_back(new BishopEffect);
  opening.push_back(new BishopEffect(false));
  opening.push_back(new PawnAdvance);
  opening.push_back(new PawnDropY(false));
  opening.push_back(new PawnDropY);
  opening.push_back(new KnightCheck);
  endgame.push_back(new PieceStand);
  endgame.push_back(new Pin);
  endgame.push_back(new King25EffectEach);
  endgame.push_back(new PawnDrop);
  endgame.push_back(new PawnDrop(false));
  endgame.push_back(new NoPawnOnStand);
  endgame.push_back(new GoldRetreat);
  endgame.push_back(new SilverRetreat);
  endgame.push_back(new KnightAdvance);
  endgame.push_back(new AllMajor);
  endgame.push_back(new KingXBlocked);
  endgame.push_back(new KingXBlockedY);
  endgame.push_back(new AllGold);
  endgame.push_back(new PtypeX);
  endgame.push_back(new PtypeY);
  endgame.push_back(new AnagumaEmpty);
  endgame.push_back(new NonPawnPieceStand);
  endgame.push_back(new King25Effect(false));
  endgame.push_back(new King25EffectY(false));
  endgame.push_back(new RookMobility);
  endgame.push_back(new BishopMobility);
  endgame.push_back(new LanceMobility);
  endgame.push_back(new RookEffect);
  endgame.push_back(new RookEffect(false));
  endgame.push_back(new BishopEffect);
  endgame.push_back(new BishopEffect(false));
  endgame.push_back(new PawnAdvance);
  endgame.push_back(new PawnDropY(false));
  endgame.push_back(new PawnDropY);
  endgame.push_back(new KnightCheck);
  both.push_back(new PieceKingRelativeBoth);
  both.push_back(new EvalComponentBoth(new NonPawnPieceStandCombination));
  both.push_back(new EvalComponentBoth(new NonPawnPieceStandTurn));
  both.push_back(new King25EffectEachX);
  both.push_back(new King25EffectEachY);
  both.push_back(new EvalComponentBoth(new RookPawnY));
  both.push_back(new RookEffectPiece);
  both.push_back(new BishopEffectPiece);
  both.push_back(new EvalComponentBoth(new PieceStandY));
  both.push_back(new EvalComponentBoth(new RookEffectPieceKingRelative));
  both.push_back(new EvalComponentBoth(new BishopEffectPieceKingRelative));
  both.push_back(new EvalComponentBoth(new RookPawnYX));
  both.push_back(new EvalComponentBoth(new PawnPtypeOPtypeO));
  both.push_back(new EvalComponentBoth(new CanCheckNonPawnPieceStandCombination));
  both.push_back(new EvalComponentBoth(new PromotedMinorPieces));
  both.push_back(new EvalComponentBoth(new PieceKingRelativeNoSupport));
  both.push_back(new EvalComponentBoth(new NonPawnAttacked));
  both.push_back(new PtypeYY);
  both.push_back(new EvalComponentBoth(new PawnPtypeOPtypeOY));
  both.push_back(new EvalComponentBoth(new PawnDropX));
  both.push_back(new EvalComponentBoth(new King3Pieces));
  both.push_back(new EvalComponentBoth(new King3PiecesXY));
  both.push_back(new King25EffectEachXY);
  both.push_back(new EvalComponentBoth(new BishopHead));
  both.push_back(new EvalComponentBoth(new BishopHeadKingRelative));
  both.push_back(new EvalComponentBoth(new KnightCheckY));
  both.push_back(new EvalComponentBoth(new KnightHead));
  both.push_back(new EvalComponentBoth(new RookPromoteDefense));
  both.push_back(new EvalComponentBoth(new PawnDropPawnStand));
  both.push_back(new EvalComponentBoth(new PawnDropPawnStandX));
  both.push_back(new EvalComponentBoth(new PawnDropPawnStandY));
  both.push_back(new EvalComponentBoth(new King25Effect2));
  both.push_back(new EvalComponentBoth(new King25EffectY2));
  addFinished();
}


int gpsshogi::ProgressBonus::effectValue(
  const osl::state::NumEffectState &state) const
{
  osl::progress::Effect5x3WithBonus progress(state);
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


int gpsshogi::ProgressBonus2::eval(
  Progress16 black, Progress16 white) const
{
  if (black.value() == white.value())
  {
    return 0;
  }
  else if (black.value() > white.value())
  {
    return value(index(black, white));
  }
  else
  {
    return -value(index(white, black));
  }
}

int gpsshogi::ProgressBonus2::eval(
  const osl::state::NumEffectState &state) const
{
  osl::progress::experimental::TestProgress progress(state);
  return eval(progress.progress16(BLACK), progress.progress16(WHITE));
}

void gpsshogi::ProgressBonus2::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  osl::progress::experimental::TestProgress progress(state);
  const Progress16 black = progress.progress16(BLACK);
  const Progress16 white = progress.progress16(WHITE);
  if (black.value() == white.value())
  {
    value = 0;
  }
  else if (black.value() > white.value())
  {
    value = this->value(index(black, white));
    diffs.push_back(std::make_pair(index(black, white) + offset, 1));
  }
  else
  {
    value = -this->value(index(white, black));
    diffs.push_back(std::make_pair(index(white, black) + offset, -1));
  }
}

void gpsshogi::ProgressBonus2::showSummary(std::ostream &os) const
{
  os << name() << std::endl;
  for (int i = 0; i < 16; ++i)
  {
    for (int j = 0; j < 16; ++j)
    {
      os << value(i * 16 + j) << " ";
    }
    os << std::endl;
  }
}


int gpsshogi::ProgressBonusAttackDefense::eval(
  const osl::state::NumEffectState &state) const
{
  osl::progress::experimental::TestProgress progress(state);
  return value(index(progress.progressAttack(BLACK), progress.progressDefense(WHITE))) -
    value(index(progress.progressAttack(WHITE), progress.progressDefense(BLACK)));
}

void gpsshogi::ProgressBonusAttackDefense::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  osl::progress::experimental::TestProgress progress(state);
  const Progress16 black_attack = progress.progressAttack(BLACK);
  const Progress16 white_attack = progress.progressAttack(WHITE);
  const Progress16 black_defense = progress.progressDefense(BLACK);
  const Progress16 white_defense = progress.progressDefense(WHITE);
  value = 0;
  if (black_attack == white_attack && black_defense == white_defense)
  {
    return;
  }
  else
  {
    value = this->value(index(black_attack, white_defense)) - this->value(index(white_attack, black_defense));
    diffs.push_back(std::make_pair(index(black_attack, white_defense) + offset, 1));
    diffs.push_back(std::make_pair(index(white_attack, black_defense) + offset, -1));
  }
}


int gpsshogi::ProgressBonusAttackDefenseAll::eval(
  const osl::state::NumEffectState &state) const
{
  osl::progress::experimental::TestProgress progress(state);
  Progress16 black_attack = progress.progressAttack(BLACK);
  Progress16 white_defense = progress.progressDefense(WHITE);
  Progress16 white_attack = progress.progressAttack(WHITE);
  Progress16 black_defense = progress.progressDefense(BLACK);
  if (black_attack.value() == white_attack.value() &&
      black_defense.value() == black_defense.value())
  {
    return 0;
  }
  else if (black_attack.value() + white_defense.value() >=
      white_attack.value() + black_defense.value())
  {
    return value(index(black_attack, white_defense,
		       white_attack, black_defense));
  }
  else
  {
    return -value(index(white_attack, black_defense,
			black_attack, white_defense));
  }
}

void gpsshogi::ProgressBonusAttackDefenseAll::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  osl::progress::experimental::TestProgress progress(state);
  const Progress16 black_attack = progress.progressAttack(BLACK);
  const Progress16 white_attack = progress.progressAttack(WHITE);
  const Progress16 black_defense = progress.progressDefense(BLACK);
  const Progress16 white_defense = progress.progressDefense(WHITE);
  if (black_attack.value() == white_attack.value() &&
      black_defense.value() == black_defense.value())
  {
    value = 0;
    return;
  }
  else if (black_attack.value() + white_defense.value() >=
      white_attack.value() + black_defense.value())
  {
    const int i = index(black_attack, white_defense,
			white_attack, black_defense);
    value = this->value(i);
    diffs.push_back(std::make_pair(i + offset, 1));
  }
  else
  {
    const int i = index(white_attack, black_defense,
			black_attack, white_defense);
    value = -this->value(i);
    diffs.push_back(std::make_pair(i + offset, -1));
  }
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
