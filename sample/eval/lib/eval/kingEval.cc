/* kingEval.cc
 */
#include "eval/kingEval.h"
#include "eval/indexCache.h"
#include "osl/centering5x3.h"
#include "osl/misc/fixedCapacityVector.h"
#include "osl/checkmate/king8Info.h"
#include <iostream>
#include <iomanip>

gpsshogi::
KingEval::KingEval()
  : HasWeights<EvalBase>(9*5)
{
}

gpsshogi::
KingEval::~KingEval()
{
}

int gpsshogi::
KingEval::index(Position p)
{
  int x = p.x();
  if (x > 5)
    x = 10-x;
  if (p.y() < 4)		// king only
    x = 1;
  return (p.y()-1)*5+x-1;
}

int gpsshogi::
KingEval::index(Piece p)
{
  Position pos = p.position();
  if (p.owner() == WHITE) 
    pos = pos.rotate180();
  return index(pos);
}

int gpsshogi::
KingEval::eval(const NumEffectState& state) const
{
  int result = 0;
  for (int i=Ptype_Table.getIndexMin(KING); 
       i<Ptype_Table.getIndexLimit(KING);
       ++i) {
    Piece king = state.getPieceOf(i);
    int value = values[index(king)];
    result += (king.owner() == BLACK) ? value : -value;
  }
  return result;
}

void gpsshogi::
KingEval::features(const NumEffectState& state, double& value,
		   vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  for (int i=Ptype_Table.getIndexMin(KING); 
       i<Ptype_Table.getIndexLimit(KING);
       ++i) {
    Piece p = state.getPieceOf(i);
    int index = this->index(p);
    v.push_back(std::make_pair(index+offset, (p.owner() == BLACK) ? 1.0 : -1.0));
    value += (p.owner() == BLACK) ? values[index] : -values[index];
  }
}

void gpsshogi::
KingEval::showSummary(std::ostream& os) const
{
  os << "King " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int y=1; y<=9; ++y) {
    for (int x=1; x<=9; ++x) {
      os << std::setw(5) << values[index(Position(x,y))];
    }
    os << "\n";
  }
}

/* ------------------------------------------------------------------------- */

gpsshogi::
PtypePosition::PtypePosition()
{
}

gpsshogi::
PtypePosition::~PtypePosition()
{
}

void gpsshogi::
PtypePosition::features(const NumEffectState& state, double& value,
		   vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  CArray<int, DIM> indices = {{ 0 }};
  for (int i=0; i<40; ++i) {
    Piece p = state.getPieceOf(i);
    if (! p.isOnBoard())
      continue;
    const int index = this->index(p);
    indices[index] += (p.owner() == BLACK) ? 1 : -1;
  }
  for (int i=0; i<DIM; ++i) {
    if (indices[i] == 0)
      continue;
    v.push_back(std::make_pair(i+offset, indices[i]));
    value += values[i]*indices[i];
  }
}

void gpsshogi::
PtypePosition::showSummary(std::ostream& os) const
{
  os << "PtypePosition " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int y=1; y<=9; ++y) {
    for (int x=1; x<=9; ++x) {
      os << std::setw(5) << value(index(Position(x,y), GOLD));
    }
    os << "\n";
  }
}

void gpsshogi::
PtypePosition::showAll(std::ostream& os) const
{
  os << "PtypePosition " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int p=PTYPE_MIN; p<PTYPE_SIZE; ++p) {
    Ptype ptype = static_cast<Ptype>(p);
    if (! isPiece(ptype))
      continue;
    os << ptype << "\n";
    for (int y=1; y<=9; ++y) {
      for (int x=1; x<=9; ++x) {
	os << std::setw(5) << value(index(Position(x,y), ptype));
      }
      os << "\n";
    }
  }
}

size_t gpsshogi::
PtypePosition::maxActive() const
{
  return 40;
}

/* ------------------------------------------------------------------------- */

gpsshogi::
KingArea::KingArea()
{
}

gpsshogi::
KingArea::~KingArea()
{
}

void gpsshogi::
KingArea::features(const NumEffectState& state, double& value,
		   vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  IndexCache<40> indices;

  {
    const Position black = state.getKingPosition(BLACK);
    const Position bcenter = Centering5x3::adjustCenter(black);
    for (int ix=0; ix<5; ++ix) {
      const int x = (black.x() > 5) ? bcenter.x()-2+ix : bcenter.x()+2-ix;
      for (int iy=0; iy<4; ++iy) {
	const int y=bcenter.y()-2+iy;
	const Piece p = state.getPieceAt(Position(x,y));
	const int index = this->index(BLACK, ix, iy, black, p);
	indices.add(index, 1.0);
	value += values[index];
      }
    }
  }
  {
    const Position white = state.getKingPosition(WHITE);
    const Position wcenter = Centering5x3::adjustCenter(white);
    for (int ix=0; ix<5; ++ix) {
      const int x = (white.x() >= 5) ? wcenter.x()-2+ix : wcenter.x()+2-ix;
      for (int iy=0; iy<4; ++iy) {
	const int y=wcenter.y()+2-iy;
	const Piece p = state.getPieceAt(Position(x,y));
	const int index = this->index(WHITE, ix, iy, white, p);
	indices.add(index, -1.0);
	value -= values[index];
      }
    }
  }
  indices.uniqWrite(v, offset);
}

void gpsshogi::
KingArea::showSummary(std::ostream& os) const
{
  os << "KingArea " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  os << "  King 1,9 v.s. EMPTY\n";
  for (int iy=0; iy<4; ++iy) {
    for (int ix=0; ix<5; ++ix) {
      os << std::setw(5) << value(index(BLACK, ix, iy, Position(1,9), Piece::EMPTY()));
    }
    os << "\n";
  }
  const Position black(8,8);
  const Position bcenter = Centering5x3::adjustCenter(black);
#if 0
  os << "  King 8,8 v.s. my Gold\n";
  for (int y=6; y<=9; ++y) {
    for (int x=9; x>=5; --x) {
      const int area_id = KingAreaFeature::areaIdBlack(black, bcenter, Position(x,y));
      os << std::setw(5) << value(index(BLACK, area_id, black, true, GOLD));
    }
    os << "\n";
  }
#endif
  os << "  King 8,8 v.s. my Rook\n";
  for (int y=6; y<=9; ++y) {
    for (int x=9; x>=5; --x) {
      const int area_id = KingAreaFeature::areaIdBlack(black, bcenter, Position(x,y));
      os << std::setw(5) << value(index(BLACK, area_id, black, true, ROOK));
    }
    os << "\n";
  }
}

void gpsshogi::
KingArea::showAll(std::ostream& os) const
{
  showSummary(os);
}

size_t gpsshogi::
KingArea::maxActive() const
{
  return 40;
}


void gpsshogi::
PieceKingRelativeFeature::featuresOneNonUniq(const NumEffectState &state,
					     IndexCacheI<MaxActiveWithDuplication> &feature_count) const
{
  const CArray<Position,2> kings = {{ 
      state.getKingPosition(BLACK),
      state.getKingPosition(WHITE),
    }};
  for (int i = 0; i < osl::Piece::SIZE; ++i)
  {
    const osl::Piece piece = state.getPieceOf(i);
    if (piece.ptype() == osl::KING || !piece.isOnBoard())
      continue;
    Player pl = piece.owner();
    const int index_attack = index(piece.owner(), kings[alt(pl)],
				   piece);
    const int index_defense = index(piece.owner(), kings[pl],
				    piece) + ONE_DIM;
    const int weight = (pl == BLACK ? 1 : -1);
    feature_count.add(index_attack, weight);
    feature_count.add(index_defense, weight);
  }
}

void gpsshogi::
PieceKingRelativeFeature::featuresOne(const NumEffectState &state,
                 features_one_t &out) const
{
  const CArray<Position,2> kings = {{
      state.getKingPosition(BLACK),
      state.getKingPosition(WHITE),
    }};
  CArray<IndexCacheI<80>,2> feature_count;
  for (int i = 0; i < osl::Piece::SIZE; ++i)
  {
    const osl::Piece piece = state.getPieceOf(i);
    if (piece.ptype() == osl::KING || !piece.isOnBoard())
      continue;
    Player pl = piece.owner();
    const int index_attack = index(piece.owner(), kings[alt(pl)],
              piece);
    const int index_defense = index(piece.owner(), kings[pl],
               piece) + ONE_DIM;
    const int weight = (pl == BLACK ? 1 : -1);
    feature_count[0].add(index_attack, weight);
    feature_count[1].add(index_defense, weight);
  }
  feature_count[0].uniqWrite(out);
  feature_count[1].uniqWrite(out);
}

template <int N>
osl::misc::CArray<int, N> gpsshogi::
PieceKingRelativeFeature::evalWithUpdateMulti(const NumEffectState& state,
					      Move moved,
					      const CArray<int, N> &last_values,
					      const Weights& w)
{
  assert(moved.ptype() != KING);
  CArray<int, N> value = last_values;
  if (moved.isDrop())
  {
    Player p = moved.player();
    const int index_attack = index(p, state.getKingPosition(alt(p)),
				   moved.ptype(), moved.to());
    const int index_defense = index(p, state.getKingPosition(p),
				    moved.ptype(), moved.to()) + ONE_DIM;
    for (int i=0; i<N; ++i)
      value[i] +=
	(w.value(index_attack+i*ONE_DIM*2) + w.value(index_defense+i*ONE_DIM*2)) *
	(moved.player() == BLACK ? 1 : -1);
    return value;
  }
  Ptype captured = moved.capturePtype();
  if (captured != PTYPE_EMPTY)
  {
    const Player p = alt(moved.player());
    const int index_attack = index(p, state.getKingPosition(alt(p)),
				   captured, moved.to());
    const int index_defense = index(p, state.getKingPosition(p),
				    captured, moved.to()) + ONE_DIM;
    for (int i=0; i<N; ++i)
      value[i] +=
	(w.value(index_attack+i*ONE_DIM*2) + w.value(index_defense+i*ONE_DIM*2)) *
	(moved.player() == BLACK ? 1 : -1);
  }
  {
    const Player p = moved.player();
    const int index_attack = index(p, state.getKingPosition(alt(p)),
				   moved.oldPtype(), moved.from());
    const int index_defense = index(p, state.getKingPosition(p),
				    moved.oldPtype(), moved.from()) + ONE_DIM;
    for (int i=0; i<N; ++i)
      value[i] -=
	(w.value(index_attack+i*ONE_DIM*2) + w.value(index_defense+i*ONE_DIM*2)) *
	(moved.player() == BLACK ? 1 : -1);
  }
  {
    const Player p = moved.player();
    const int index_attack = index(p, state.getKingPosition(alt(p)),
				   moved.ptype(), moved.to());
    const int index_defense = index(p, state.getKingPosition(p),
				    moved.ptype(), moved.to()) + ONE_DIM;
    for (int i=0; i<N; ++i)
      value[i] +=
	(w.value(index_attack+i*ONE_DIM*2) + w.value(index_defense+i*ONE_DIM*2)) *
	(moved.player() == BLACK ? 1 : -1);
  }
  return value;
}

osl::misc::CArray<int, 2> gpsshogi::
PieceKingRelativeBoth::evalWithUpdateBoth(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 2> &last_values) const
{
  if (moved.isPass())
    return last_values;
  if (moved.ptype() == KING)
  {
    return evalBoth(state);
  }
  return PieceKingRelativeFeature::evalWithUpdateMulti<2>(state, moved, last_values, *this);
}
osl::misc::CArray<int, 3> gpsshogi::
PieceKingRelativeTri::evalWithUpdateTri(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 3> &last_values) const
{
  if (moved.isPass())
    return last_values;
  if (moved.ptype() == KING)
  {
    return evalTri(state);
  }
  return PieceKingRelativeFeature::evalWithUpdateMulti<3>(state, moved, last_values, *this);
}
osl::misc::CArray<int, 4> gpsshogi::
PieceKingRelativeQuad::evalWithUpdateQuad(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 4> &last_values) const
{
  if (moved.isPass())
    return last_values;
  if (moved.ptype() == KING)
  {
    return evalQuad(state);
  }
  return PieceKingRelativeFeature::evalWithUpdateMulti<4>(state, moved, last_values, *this);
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
  if (moved.isPass())
    return last_value;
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
  IndexCache<40> feature_count;
  for (int i = 0; i < osl::Piece::SIZE; ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.ptype() == KING || !piece.isOnBoard())
      continue;
    const int idx = index(state, piece);
    feature_count.add(idx, piece.owner() == BLACK ? 1.0 : -1.0);
    value += values[idx] * (piece.owner() == BLACK ? 1.0 : -1.0);
  }
  feature_count.uniqWrite(diffs, offset);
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


int gpsshogi::PieceKingRelativeAbs::eval(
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

int gpsshogi::PieceKingRelativeAbs::evalWithUpdate(
  const osl::state::NumEffectState &state,
  osl::Move moved, int last_value) const
{
  if (moved.isPass())
    return last_value;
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

void gpsshogi::
PieceKingRelativeAbs::features(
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

int gpsshogi::PieceKingRelativeAbs::index(
  const NumEffectState &state,
  const PtypeO ptypeO,
  const Position position) const
{
  // [PTYPE][KING_X(1-9)][KING_Y(1-9)][X(1-9)][Y(1-9)]
  const Player player = getOwner(ptypeO);
  const Position king =
    state.getKingPosition(is_attack ? alt(player) : player);
  const int king_x = (player == osl::BLACK ? king.x() : 10 - king.x());
  const int king_y = (player == osl::BLACK ? king.y() : 10 - king.y());
  const int piece_x =
    (player == osl::BLACK ? position.x() : 10 - position.x());
  const int piece_y =
    (player == osl::BLACK ? position.y() : 10 - position.y());

  return (getPtype(ptypeO) - PTYPE_PIECE_MIN) * 9 * 9 * 9 * 9 +
    (king_x - 1) * 9 * 9 * 9 +
    (king_y - 1) * 9 * 9 +
    (piece_x - 1) * 9 +
    (piece_y - 1);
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
  if (moved.isPass())
    return last_value;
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



inline
int gpsshogi::PieceKingRelativeBase::
pieceValue(const osl::Position king,const osl::Piece piece) const
{
  const int i = index(piece.owner(), king, piece.position(), piece.ptype());
  const int value = this->value(i);
  if (piece.owner() == osl::BLACK)
    return value;
  else
    return -value;
}

inline
int gpsshogi::PieceKingRelativeBase::pieceValue(
  const osl::state::NumEffectState &state,
  const osl::Piece piece) const
{
  const osl::Player p = is_attack ? osl::alt(piece.owner()) : piece.owner();
  osl::Position king = state.getKingPosition(p);
  return pieceValue(king, piece);
}

int gpsshogi::PieceKingRelativeBase::eval(
  const osl::state::NumEffectState &state) const
{
  int result = 0;
  const CArray<Position,2> kings = {{ 
      state.getKingPosition(BLACK),
      state.getKingPosition(WHITE),
    }};
  for (int i = 0; i < osl::Piece::SIZE; ++i)
  {
    const osl::Piece piece = state.getPieceOf(i);
    if (piece.ptype() == osl::KING || !piece.isOnBoard())
      continue;
    Player pl = piece.owner();
    if (is_attack) 
      pl = alt(pl);
    result += pieceValue(kings[pl], piece);
  }
  return result;
}

int gpsshogi::PieceKingRelativeBase::evalWithUpdate(
  const osl::state::NumEffectState &state, osl::Move moved,
  int last_value) const
{
  if (moved.isPass())
    return last_value;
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
  if (moved.capturePtype() != PTYPE_EMPTY)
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
  IndexCache<40> feature_count;
  for (int i = 0; i < osl::Piece::SIZE; ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.ptype() == KING || !piece.isOnBoard())
      continue;

    const osl::Player p = is_attack ? osl::alt(piece.owner()) : piece.owner();
    const int idx = index(piece.ptype(),
			  distanceIndex(piece.owner(),
					state.getKingPosition(p),
					piece.position()));
    double v = (piece.owner()== BLACK) ? 1.0 : -1.0;
    feature_count.add(idx, v);
    value += this->value(idx) * v;
  }
  feature_count.uniqWrite(diffs, offset);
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
  King8Info black_king = state.king8Info(BLACK);
  King8Info white_king = state.king8Info(WHITE);
  const Piece black_king_piece = state.getKingPiece<BLACK>();
  const Piece white_king_piece = state.getKingPiece<WHITE>();
  for (int i = UL; i <= 7; ++i)
  {
    const Direction dir = static_cast<Direction>(i);
    const EffectState black_effect_state = effectState(state, BLACK, dir);
    if (black_effect_state != NOT_EMPTY && isTarget(black_king))
    {
      result -= value(index(black_king_piece,
			    dir, black_effect_state));
    }
    const EffectState white_effect_state = effectState(state, WHITE, dir);
    if (white_effect_state != NOT_EMPTY && isTarget(white_king))
    {
      result += value(index(white_king_piece,
			    dir, white_effect_state));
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
  King8Info black_king = state.king8Info(BLACK);
  King8Info white_king = state.king8Info(WHITE);
  const Piece black_king_piece = state.getKingPiece<BLACK>();
  const Piece white_king_piece = state.getKingPiece<WHITE>();
  const bool black_is_target = isTarget(black_king);
  const bool white_is_target = isTarget(white_king);
  if (!black_is_target && !white_is_target)
    return;
  for (int i = UL; i <= 7; ++i)
  {
    const Direction dir = static_cast<Direction>(i);
    const EffectState black_effect_state = effectState(state, BLACK, dir);
    const EffectState white_effect_state = effectState(state, WHITE, dir);
    const int black_index =
      (black_effect_state != NOT_EMPTY && black_is_target) ?
      index(black_king_piece, dir, black_effect_state) : -1;
    const int white_index =
      (white_effect_state != NOT_EMPTY && white_is_target) ?
      index(white_king_piece, dir, white_effect_state) : -1;
      
    if (black_index != white_index)
    {
      if (black_index != -1)
      {
	value -= this->value(black_index);
	diffs.push_back(std::make_pair(offset + black_index, -1));
      }
      if (white_index != -1)
      {
	value += this->value(white_index);
	diffs.push_back(std::make_pair(offset + white_index, 1));
      }
    }
  }
}

int gpsshogi::
King8EffectEmptyPosition::index(Piece,
				const Direction dir,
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
      os << value(index(Piece::EMPTY() /* dummy */,
			dir, static_cast<EffectState>(j))) << " ";
    }
    os << std::endl;
  }
}

int gpsshogi::
King8EffectEmptyPositionY::index(Piece king,
				 const Direction dir,
				 EffectState state) const
{
  const int y = ((king.owner() == BLACK) ?
		 king.position().y() : 10 - king.position().y());
  return (dir * 4 + state) * 9 + y - 1;
}

void gpsshogi::King8EffectEmptyPositionY::showSummary(std::ostream &os) const
{
  os << name() << std::endl;
  for (int y = 1; y <= 9; ++y)
  {
    os << "Y: " << y << std::endl;
    for (int i = UL; i <= 7; ++i)
    {
      const Direction dir = static_cast<Direction>(i);
      os << dir << " ";
      for (int j = NO_EFFECT; j <= MORE_EFFECT_KING_ONLY; ++j)
      {
	os << value(index(Piece::makeKing(BLACK, Position(1, y)),
		      dir, static_cast<EffectState>(j))) << " ";
      }
      os << std::endl;
    }
  }
}

gpsshogi::King8EffectDefensePositionY::EffectState
gpsshogi::King8EffectDefensePositionY::effectState(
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

bool::gpsshogi::King8EffectEmptyPositionDBlocked::isBlocked(
  const osl::checkmate::King8Info &info)
{
  return (info.liberty() & (DirectionTraits<DL>::mask |
			    DirectionTraits<D>::mask |
			    DirectionTraits<DR>::mask)) == 0;
}

bool::gpsshogi::King8EffectEmptyPositionUBlocked::isBlocked(
  const osl::checkmate::King8Info &info)
{
  return (info.liberty() & (DirectionTraits<UL>::mask |
			    DirectionTraits<U>::mask |
			    DirectionTraits<UR>::mask)) == 0;
}

bool::gpsshogi::King8EffectEmptyPositionLBlocked::isBlocked(
  const osl::checkmate::King8Info &info)
{
  return (info.liberty() & (DirectionTraits<UL>::mask |
			    DirectionTraits<L>::mask |
			    DirectionTraits<DL>::mask)) == 0;
}

bool::gpsshogi::King8EffectEmptyPositionRBlocked::isBlocked(
  const osl::checkmate::King8Info &info)
{
  return (info.liberty() & (DirectionTraits<UR>::mask |
			    DirectionTraits<R>::mask |
			    DirectionTraits<DR>::mask)) == 0;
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
  effect = std::min(127, count);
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
    value += this->value(black_index);

    const int white_index = index(white_effect, white_piece);
    value -= this->value(white_index);

    if (black_index < white_index) 
    {
      diffs.push_back(std::make_pair(offset + black_index,1));
      diffs.push_back(std::make_pair(offset + white_index,-1));
    }
    else
    {
      diffs.push_back(std::make_pair(offset + white_index,-1));
      diffs.push_back(std::make_pair(offset + black_index,1));
    }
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
    value += this->value(black_index);

    const int white_index = index(king_y_to_white, white_effect, white_piece);
    value -= this->value(white_index);

    if (black_index < white_index) 
    {  
      diffs.push_back(std::make_pair(offset + black_index, 1));
      diffs.push_back(std::make_pair(offset + white_index, -1));
    }
    else
    {
      diffs.push_back(std::make_pair(offset + white_index, -1));
      diffs.push_back(std::make_pair(offset + black_index, 1));
    }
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



void gpsshogi::King25EffectXY::countEffectAndPieces(
  const osl::state::NumEffectState &state,
  const osl::Player player,
  int &effect,
  int &piece,
  int &king_x,
  int &king_y) const
{
  const Player king_player = is_attack ? alt(player) : player;
  const Position king = state.getKingPosition(king_player);
  if (king_player == BLACK)
    king_y = king.y();
  else
    king_y = 10 - king.y();
  if (king.x() > 5)
    king_x = 10 - king.x();
  else
    king_x = king.x();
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

int gpsshogi::King25EffectXY::indexY(int king_y, int effect,
				     int piece_count) const
{
  return DIM_X + effect + 128 * piece_count + 128 * 17 * (king_y - 1);
}


int gpsshogi::King25EffectXY::indexX(int king_x, int effect,
				     int piece_count) const
{
  return effect + 128 * piece_count + 128 * 17 * (king_x - 1);
}

int gpsshogi::King25EffectXY::eval(const osl::state::NumEffectState &state) const
{
  int black_effect, black_piece, white_effect, white_piece;
  int king_x_to_black, king_x_to_white;
  int king_y_to_black, king_y_to_white;
  countEffectAndPieces(state, osl::BLACK, black_effect, black_piece,
		       king_x_to_black, king_y_to_black);
  countEffectAndPieces(state, osl::WHITE, white_effect, white_piece,
		       king_x_to_white, king_y_to_white);
  return value(indexY(king_y_to_black, black_effect, black_piece)) -
    value(indexY(king_y_to_white, white_effect, white_piece)) +
    value(indexX(king_x_to_black, black_effect, black_piece)) -
    value(indexX(king_x_to_white, white_effect, white_piece));
}

void gpsshogi::King25EffectXY::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  int black_effect, black_piece, white_effect, white_piece,
    king_x_to_black, king_x_to_white, king_y_to_black, king_y_to_white;
  countEffectAndPieces(state, osl::BLACK, black_effect, black_piece,
		       king_x_to_black, king_y_to_black);
  countEffectAndPieces(state, osl::WHITE, white_effect, white_piece,
		       king_x_to_white, king_y_to_white);
  if (black_effect != white_effect || black_piece != white_piece ||
      king_y_to_black != king_y_to_white)
  {
    const int black_index = indexY(king_y_to_black, black_effect, black_piece);
    diffs.push_back(std::make_pair(offset + black_index,
				   1));
    value += this->value(black_index);

    const int white_index = indexY(king_y_to_white, white_effect, white_piece);
    diffs.push_back(std::make_pair(offset + white_index,
				   -1));
    value -= this->value(white_index);
  }
  if (black_effect != white_effect || black_piece != white_piece ||
      king_x_to_black != king_x_to_white)
  {
    const int black_index = indexX(king_x_to_black, black_effect, black_piece);
    diffs.push_back(std::make_pair(offset + black_index,
				   1));
    value += this->value(black_index);

    const int white_index = indexX(king_x_to_white, white_effect, white_piece);
    diffs.push_back(std::make_pair(offset + white_index,
				   -1));
    value -= this->value(white_index);
  }
}

void gpsshogi::King25EffectXY::showAll(std::ostream &os) const
{
  os << name() << std::endl;
  for (int x = 1; x <= 5; x++)
  {
    os << "X: " << x << std::endl;
    for (int piece_count = 0; piece_count <= 16; ++piece_count)
    {
      os << piece_count << ": ";
      for (int effect_count = 0; effect_count < 128; ++effect_count)
      {
	os << value(indexX(x, effect_count, piece_count)) << " ";
      }
      os << std::endl;
    }
  }
  for (int y = 1; y <= 9; y++)
  {
    os << "Y: " << y << std::endl;
    for (int piece_count = 0; piece_count <= 16; ++piece_count)
    {
      os << piece_count << ": ";
      for (int effect_count = 0; effect_count < 128; ++effect_count)
      {
	os << value(indexY(y, effect_count, piece_count)) << " ";
      }
      os << std::endl;
    }
  }
}


void gpsshogi::King25Effect2::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &features) const
{
  int black_effect, black_piece, white_effect, white_piece, dummy;
  countEffectAndPieces(state, osl::BLACK, black_effect, black_piece, dummy);
  countEffectAndPieces(state, osl::WHITE, white_effect, white_piece, dummy);
  const int black_stand_count =
    state.countPiecesOnStand<ROOK>(BLACK) +
    state.countPiecesOnStand<BISHOP>(BLACK) +
    state.countPiecesOnStand<GOLD>(BLACK) +
    state.countPiecesOnStand<SILVER>(BLACK);
  const int white_stand_count =
    state.countPiecesOnStand<ROOK>(WHITE) +
    state.countPiecesOnStand<BISHOP>(WHITE) +
    state.countPiecesOnStand<GOLD>(WHITE) +
    state.countPiecesOnStand<SILVER>(WHITE);
  features.add(index(black_effect, black_piece, black_stand_count), 1);
  features.add(index(white_effect, white_piece, white_stand_count), -1);
}

void gpsshogi::King25EffectY2::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &features) const
{
  int black_effect, black_piece, white_effect, white_piece,
    black_king_y, white_king_y;
  King25Effect2::countEffectAndPieces(state, osl::BLACK, black_effect, black_piece, black_king_y);
  King25Effect2::countEffectAndPieces(state, osl::WHITE, white_effect, white_piece, white_king_y);
  const int black_stand_count =
    state.countPiecesOnStand<ROOK>(BLACK) +
    state.countPiecesOnStand<BISHOP>(BLACK) +
    state.countPiecesOnStand<GOLD>(BLACK) +
    state.countPiecesOnStand<SILVER>(BLACK);
  const int white_stand_count =
    state.countPiecesOnStand<ROOK>(WHITE) +
    state.countPiecesOnStand<BISHOP>(WHITE) +
    state.countPiecesOnStand<GOLD>(WHITE) +
    state.countPiecesOnStand<SILVER>(WHITE);
  features.add(index(black_king_y, black_effect, black_piece, black_stand_count), 1);
  features.add(index(white_king_y, white_effect, white_piece, white_stand_count), -1);
}


void gpsshogi::King25EffectSupported::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &features) const
{
  int black_effect, black_supported, white_effect, white_supported, dummy;
  countEffectAndPieces(state, osl::BLACK, black_effect,
		       black_supported, dummy);
  countEffectAndPieces(state, osl::WHITE, white_effect,
		       white_supported, dummy);
  features.add(index(black_effect, black_supported), 1);
  features.add(index(white_effect, white_supported), -1);
}

void gpsshogi::King25EffectSupportedY::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &features) const
{
  int black_effect, black_supported, white_effect, white_supported, black_y, white_y;
  King25EffectSupported::countEffectAndPieces(state, osl::BLACK, black_effect,
					      black_supported, black_y);
  King25EffectSupported::countEffectAndPieces(state, osl::WHITE, white_effect,
					      white_supported, white_y);
  features.add(index(black_effect, black_supported, black_y), 1);
  features.add(index(white_effect, white_supported, white_y), -1);
}


namespace gpsshogi
{
  template class PieceKingRelativeAbsBase<((osl::PTYPE_MAX - osl::PTYPE_PIECE_MIN + 1) *
					   9 * 9 * 17), true>;
  template class PieceKingRelativeAbsBase<((osl::PTYPE_MAX - osl::PTYPE_PIECE_MIN + 1) *
					   9 * 9 * 17), false>;
  template class PieceKingRelativeAbsBase<((osl::PTYPE_MAX - osl::PTYPE_PIECE_MIN + 1) *
					   5 * 9 * 17), true>;
  template class PieceKingRelativeAbsBase<((osl::PTYPE_MAX - osl::PTYPE_PIECE_MIN + 1) *
					   5 * 9 * 17), false>;
}



// x: [-2, 2], y: [-2, 2]
int gpsshogi::King25Empty::index(int rel_x, int rel_y) const
{
  return (rel_y + 2) * 3 + std::abs(rel_x);
}

template <osl::Player P>
void gpsshogi::King25Empty::stateOne(const NumEffectState &state,
				     CArray<int, DIM> &result) const
{
  const Position king = state.getKingPosition<P>();
  const int min_x = std::max(1, king.x() - 2);
  const int max_x = std::min(9, king.x() + 2);
  const int min_y = std::max(1, king.y() - 2);
  const int max_y = std::min(9, king.y() + 2);
  for (int x = min_x; x <= max_x; ++x)
  {
    for (int y = min_y; y <= max_y; ++y)
    {
      Position target(x, y);
      if (target.isOnBoard() && isTarget(state, target, P))
      {
	if (P == BLACK)
	  ++result[index(x - king.x(), y - king.y())];
	else
	  --result[index(king.x() - x, king.y() - y)];
      }
    }
  }
}

int gpsshogi::King25Empty::eval(const NumEffectState &state) const
{
  int result = 0;
  CArray<int, DIM> feature_count;
  feature_count.fill(0);
  stateOne<BLACK>(state, feature_count);
  stateOne<WHITE>(state, feature_count);
  for (size_t i = 0; i < feature_count.size(); ++i)
  {
    result += this->value(i) * feature_count[i];
  }
  return result;
}

void gpsshogi::King25Empty::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  CArray<int, DIM> feature_count;
  feature_count.fill(0);
  stateOne<BLACK>(state, feature_count);
  stateOne<WHITE>(state, feature_count);
  for (size_t i = 0; i < feature_count.size(); ++i)
  {
    if (feature_count[i] != 0)
    {
      diffs.push_back(std::make_pair(offset+i, feature_count[i]));
      value += this->value(i) * feature_count[i];
    }
  }
}

void gpsshogi::King25Empty::showSummary(std::ostream &os) const
{
  os << name() << std::endl;
  for (int y = -2; y <= 2; ++y)
  {
    for (int x = 0; x <= 2; ++x)
    {
      os << this->value(index(x, y)) << " ";
    }
    os << std::endl;
  }
}

bool gpsshogi::King25Empty::isTarget(const NumEffectState &state,
				     const Position pos,
				     const Player) const
{
  return state.getPieceAt(pos).isEmpty();
}

bool gpsshogi::King25EmptyNoEffect::isTarget(const NumEffectState &state,
					     const Position pos,
					     const Player defense) const
{
  if (!state.getPieceAt(pos).isEmpty())
    return false;

  int defense_effect = state.countEffect(defense, pos);
  const Position king = state.getKingPosition(defense);
  if (std::abs(king.x() - pos.x()) <= 1 &&
      std::abs(king.y() - pos.y()) <= 1)
  {
    return defense_effect == 1;
  }
  else
    return defense_effect == 0;
}



int gpsshogi::King25EmptyAbs::index(Position king,
				    Position target,
				    Player player) const
{
  int x, target_x;
  if ((player == BLACK && king.x() >= 6) ||
      (player == WHITE && king.x() >= 5))
  {
    x = 10 - king.x();
    target_x = 10 - target.x();
  }
  else
  {
    x = king.x();
    target_x = target.x();
  }
  const int y = (player == BLACK ? king.y() : 10 - king.y());
  const int target_y = (player == BLACK ? target.y() : 10 - target.y());

  return target_y - y + 2 + (target_x - x + 2 ) * 5 + (y - 1) * 5 * 5
    + (x - 1) * 5 * 5 * 9;
}

template <osl::Player Defense>
int gpsshogi::King25EmptyAbs::evalOne(
  const osl::state::NumEffectState &state) const
{
  int result = 0;
  const Position king = state.getKingPosition<Defense>();
  const int min_x = std::max(1, king.x() - 2);
  const int max_x = std::min(9, king.x() + 2);
  const int min_y = std::max(1, king.y() - 2);
  const int max_y = std::min(9, king.y() + 2);
  for (int x = min_x; x <= max_x; ++x)
  {
    for (int y = min_y; y <= max_y; ++y)
    {
      Position target(x, y);
      if (target.isOnBoard() && state.getPieceAt(target).isEmpty())
      {
	result += value(index(king, target, Defense));
      }
    }
  }
  if (Defense == BLACK)
    return result;
  else
    return -result;
}

int gpsshogi::King25EmptyAbs::eval(
  const osl::state::NumEffectState &state) const
{
  return evalOne<BLACK>(state) + evalOne<WHITE>(state);
}

int gpsshogi::King25EmptyAbs::evalWithUpdate(
  const osl::state::NumEffectState &state, osl::Move moved,
  int last_value) const
{
  if (moved.isPass())
    return last_value;
  if (moved.ptype() == osl::KING)
  {
    return eval(state);
  }
  const osl::Position self_king = state.getKingPosition(moved.player());
  const osl::Position opp_king = state.getKingPosition(alt(moved.player()));
  int result = last_value;

  if (!moved.isDrop())
  {
    const Position from = moved.from();
    if (std::abs(self_king.x() - moved.from().x()) <= 2 &&
	std::abs(self_king.y() - moved.from().y()) <= 2)
    {
      result += value(index(self_king, moved.from(), moved.player())) *
	(moved.player() == BLACK ? 1 : -1);
    }

    if (std::abs(opp_king.x() - moved.from().x()) <= 2 &&
	std::abs(opp_king.y() - moved.from().y()) <= 2)
    {
      result -= value(index(opp_king, moved.from(), alt(moved.player()))) *
	(moved.player() == BLACK ? 1 : -1);
    }
  }

  Ptype captured = moved.capturePtype();
  if (captured == PTYPE_EMPTY)
  {
    const Position to = moved.to();
    if (std::abs(self_king.x() - moved.to().x()) <= 2 &&
	std::abs(self_king.y() - moved.to().y()) <= 2)
    {
      result -= value(index(self_king, moved.to(), moved.player())) *
	(moved.player() == BLACK ? 1 : -1);
    }
    if (std::abs(opp_king.x() - moved.to().x()) <= 2 &&
	std::abs(opp_king.y() - moved.to().y()) <= 2)
    {
      result += value(index(opp_king, moved.to(), alt(moved.player()))) *
	(moved.player() == BLACK ? 1 : -1);
    }
  }
  return result;
}

template <osl::Player Defense>
void gpsshogi::King25EmptyAbs::oneFeature(
  const osl::state::NumEffectState &state,
  CArray<int, DIM> &features) const
{
  const Position king = state.getKingPosition<Defense>();
  const int min_x = std::max(1, king.x() - 2);
  const int max_x = std::min(9, king.x() + 2);
  const int min_y = std::max(1, king.y() - 2);
  const int max_y = std::min(9, king.y() + 2);
  for (int x = min_x; x <= max_x; ++x)
  {
    for (int y = min_y; y <= max_y; ++y)
    {
      Position target(x, y);
      if (target.isOnBoard() && state.getPieceAt(target).isEmpty())
      {
	if (Defense == BLACK)
	  ++features[index(king, target, Defense)];
	else
	  --features[index(king, target, Defense)];
      }
    }
  }
}

void gpsshogi::King25EmptyAbs::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  CArray<int, DIM> feature_count;
  feature_count.fill(0);
  oneFeature<BLACK>(state, feature_count);
  oneFeature<WHITE>(state, feature_count);
  for (size_t i = 0; i < feature_count.size(); ++i)
  {
    if (feature_count[i] != 0)
    {
      diffs.push_back(std::make_pair(offset+i, feature_count[i]));
      value += feature_count[i] * this->value(i);
    }
  }
}



gpsshogi::King25EffectEach::EffectState gpsshogi::
King25EffectEach::effectState(const NumEffectState &state,
			      Position target, Player defense)
{
  if (!state.hasEffectBy(alt(defense), target))
  {
    return static_cast<EffectState>(std::min(2, state.countEffect(defense, target)));
  }
  const int diff = state.countEffect(defense, target) -
    state.countEffect(alt(defense), target);
  return static_cast<EffectState>(std::max(-2, std::min(2, diff)) + ATTACK_DIFF_0);
}

int gpsshogi::King25EffectEach::index(
  const NumEffectState &state, Position target, Player defense) const
{
  const Position king = state.getKingPosition(defense);
  const Piece piece = state.getPieceAt(target);
  // [0, 2]
  const int rel_x = std::abs(king.x() - target.x());
  // [-2, +2]
  const int rel_y = (target.y() - king.y()) * (defense == BLACK ? 1 : -1);
  int piece_owner;
  if (piece.isEmpty())
    piece_owner = 0;
  else if (piece.owner() == defense)
    piece_owner = 1;
  else
    piece_owner = 2;

  int val = rel_y + 2 +
    rel_x * 5 + effectState(state, target, defense) * 5 * 3 +
    piece_owner * 5 * 3 * 8;
  return val;
}

template <osl::Player Defense>
int gpsshogi::King25EffectEach::evalOne(
  const osl::state::NumEffectState &state) const
{
  int result = 0;
  const Position king = state.getKingPosition<Defense>();
  const int min_x = std::max(1, king.x() - 2);
  const int max_x = std::min(9, king.x() + 2);
  const int min_y = std::max(1, king.y() - 2);
  const int max_y = std::min(9, king.y() + 2);
  for (int x = min_x; x <= max_x; ++x)
  {
    for (int y = min_y; y <= max_y; ++y)
    {
      Position target(x, y);
      result += value(index(state, target, Defense));
    }
  }
  if (Defense == BLACK)
    return result;
  else
    return -result;
}

int gpsshogi::King25EffectEach::eval(const NumEffectState &state) const
{
  return evalOne<BLACK>(state) + evalOne<WHITE>(state);
}

int gpsshogi::
King25EffectEach::evalWithUpdate(const NumEffectState &state,
				 Move move, int last_value) const
{
  if (move.isPass())
    return last_value;
  BoardMask mask = state.changedEffects();
  mask.set(move.from());
  mask.set(move.to());
  if (mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<BLACK>())) ||
      mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<WHITE>())))
    return eval(state);

  return last_value;
}

template <osl::Player Defense>
void gpsshogi::King25EffectEach::featureOne(
  const osl::state::NumEffectState &state,
  CArray<int, DIM> &feature_count) const
{
  const Position king = state.getKingPosition<Defense>();
  const int min_x = std::max(1, king.x() - 2);
  const int max_x = std::min(9, king.x() + 2);
  const int min_y = std::max(1, king.y() - 2);
  const int max_y = std::min(9, king.y() + 2);
  for (int x = min_x; x <= max_x; ++x)
  {
    for (int y = min_y; y <= max_y; ++y)
    {
      Position target(x, y);
      if (Defense == BLACK)
	++feature_count[index(state, target, Defense)];
      else
	--feature_count[index(state, target, Defense)];
    }
  }
}

void gpsshogi::King25EffectEach::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  CArray<int, DIM> feature_count;
  feature_count.fill(0);
  featureOne<BLACK>(state, feature_count);
  featureOne<WHITE>(state, feature_count);
  for (size_t i = 0; i < feature_count.size(); ++i)
  {
    if (feature_count[i] != 0)
    {
      diffs.push_back(std::make_pair(offset+i, feature_count[i]));
      value += feature_count[i] * this->value(i);
    }
  }
}


template <osl::Player Defense>
void gpsshogi::King25EffectEachYFeatures::featureOne(
  const osl::state::NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &features) const
{
  const Position king = state.getKingPosition<Defense>();
  const int min_x = std::max(1, king.x() - 2);
  const int max_x = std::min(9, king.x() + 2);
  const int min_y = std::max(1, king.y() - 2);
  const int max_y = std::min(9, king.y() + 2);
  for (int x = min_x; x <= max_x; ++x)
  {
    for (int y = min_y; y <= max_y; ++y)
    {
      Position target(x, y);
      if (Defense == BLACK)
	features.add(index(state, target, Defense), 1);
      else
	features.add(index(state, target, Defense), -1);
    }
  }
}

void gpsshogi::King25EffectEachYFeatures::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  featureOne<BLACK>(state, diffs);
  featureOne<WHITE>(state, diffs);
}

osl::misc::CArray<int, 2> gpsshogi::King25EffectEachY::evalWithUpdateBoth(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 2> &last_values) const
{
  if (moved.isPass())
    return last_values;
  BoardMask mask = state.changedEffects();
  mask.set(moved.from());
  mask.set(moved.to());
  if (mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<BLACK>())) ||
      mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<WHITE>())))
    return evalBoth(state);

  return last_values;
}
osl::misc::CArray<int, 3> gpsshogi::King25EffectEachYTri::evalWithUpdateTri(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 3> &last_values) const
{
  if (moved.isPass())
    return last_values;
  BoardMask mask = state.changedEffects();
  mask.set(moved.from());
  mask.set(moved.to());
  if (mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<BLACK>())) ||
      mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<WHITE>())))
    return evalTri(state);

  return last_values;
}
osl::misc::CArray<int, 4> gpsshogi::King25EffectEachYQuad::evalWithUpdateQuad(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 4> &last_values) const
{
  if (moved.isPass())
    return last_values;
  BoardMask mask = state.changedEffects();
  mask.set(moved.from());
  mask.set(moved.to());
  if (mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<BLACK>())) ||
      mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<WHITE>())))
    return evalQuad(state);

  return last_values;
}

template <osl::Player Defense>
void gpsshogi::King25EffectEachXFeatures::featureOne(
  const osl::state::NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &features) const
{
  const Position king = state.getKingPosition<Defense>();
  const int min_x = std::max(1, king.x() - 2);
  const int max_x = std::min(9, king.x() + 2);
  const int min_y = std::max(1, king.y() - 2);
  const int max_y = std::min(9, king.y() + 2);
  for (int x = min_x; x <= max_x; ++x)
  {
    for (int y = min_y; y <= max_y; ++y)
    {
      Position target(x, y);
      if (Defense == BLACK)
	features.add(index(state, target, Defense), 1);
      else
	features.add(index(state, target, Defense), -1);
    }
  }
}

void gpsshogi::King25EffectEachXFeatures::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  featureOne<BLACK>(state, diffs);
  featureOne<WHITE>(state, diffs);
}

osl::misc::CArray<int, 2> gpsshogi::King25EffectEachX::evalWithUpdateBoth(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 2> &last_values) const
{
  if (moved.isPass())
    return last_values;
  BoardMask mask = state.changedEffects();
  mask.set(moved.from());
  mask.set(moved.to());
  if (mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<BLACK>())) ||
      mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<WHITE>())))
    return evalBoth(state);

  return last_values;
}
osl::misc::CArray<int, 3> gpsshogi::King25EffectEachXTri::evalWithUpdateTri(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 3> &last_values) const
{
  if (moved.isPass())
    return last_values;
  BoardMask mask = state.changedEffects();
  mask.set(moved.from());
  mask.set(moved.to());
  if (mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<BLACK>())) ||
      mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<WHITE>())))
    return evalTri(state);
  return last_values;
}
osl::misc::CArray<int, 4> gpsshogi::King25EffectEachXQuad::evalWithUpdateQuad(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 4> &last_values) const
{
  if (moved.isPass())
    return last_values;
  BoardMask mask = state.changedEffects();
  mask.set(moved.from());
  mask.set(moved.to());
  if (mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<BLACK>())) ||
      mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<WHITE>())))
    return evalQuad(state);
  return last_values;
}

template <osl::Player Defense>
void gpsshogi::King25EffectEachXYFeatures::featureOne(
  const osl::state::NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &features) const
{
  const Position king = state.getKingPosition<Defense>();
  const int min_x = std::max(1, king.x() - 2);
  const int max_x = std::min(9, king.x() + 2);
  const int min_y = std::max(1, king.y() - 2);
  const int max_y = std::min(9, king.y() + 2);
  for (int x = min_x; x <= max_x; ++x)
  {
    for (int y = min_y; y <= max_y; ++y)
    {
      Position target(x, y);
      if (Defense == BLACK)
	features.add(index(state, target, Defense), 1);
      else
	features.add(index(state, target, Defense), -1);
    }
  }
}

void gpsshogi::King25EffectEachXYFeatures::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  featureOne<BLACK>(state, diffs);
  featureOne<WHITE>(state, diffs);
}

osl::misc::CArray<int, 2> gpsshogi::King25EffectEachXY::evalWithUpdateBoth(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 2> &last_values) const
{
  if (moved.isPass())
    return last_values;
  BoardMask mask = state.changedEffects();
  mask.set(moved.from());
  mask.set(moved.to());
  if (mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<BLACK>())) ||
      mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<WHITE>())))
    return evalBoth(state);

  return last_values;
}
osl::misc::CArray<int, 3> gpsshogi::King25EffectEachXYTri::evalWithUpdateTri(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 3> &last_values) const
{
  if (moved.isPass())
    return last_values;
  BoardMask mask = state.changedEffects();
  mask.set(moved.from());
  mask.set(moved.to());
  if (mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<BLACK>())) ||
      mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<WHITE>())))
    return evalTri(state);

  return last_values;
}
osl::misc::CArray<int, 4> gpsshogi::King25EffectEachXYQuad::evalWithUpdateQuad(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 4> &last_values) const
{
  if (moved.isPass())
    return last_values;
  BoardMask mask = state.changedEffects();
  mask.set(moved.from());
  mask.set(moved.to());
  if (mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<BLACK>())) ||
      mask.anyInRange(Board_Mask_Table5x5.mask(state.getKingPosition<WHITE>())))
    return evalQuad(state);

  return last_values;
}


int gpsshogi::KingXBlocked::index(const NumEffectState &state,
				  Piece king, int diff) const
{
  const int king_x = king.position().x();
  if (king.owner() == BLACK)
  {
    const int target_x = (king_x > 5) ? 10 - king_x : king_x;
    int x_diff = diff;
    if (king_x >= 6)
      x_diff = -x_diff;
    return target_x - 1 + (x_diff == 1 ? 0 : 5);
  }
  else
  {
    const int target_x = (king_x > 5) ? 10 - king_x : king_x;
    int x_diff = diff;
    if (king_x >= 5)
      x_diff = -x_diff;
    return target_x - 1 + (x_diff == 1 ? 0 : 5);
  }
}

template <osl::Player P>
bool gpsshogi::KingXBlocked::isBlocked(const NumEffectState &state,
				       int diff)
{
  const Position pos = state.getKingPosition<P>();
  const int target_x = pos.x() + diff;
  for (int y = pos.y() - 1; y <= pos.y() + 1; ++y)
  {
    Position p(target_x, y);
    if (p.isOnBoard() && !state.getPieceAt(p).isOnBoardByOwner<P>() &&
	!state.hasEffectBy<PlayerTraits<P>::opponent>(p))

    {
      return false;
    }
  }
  return true;
}

int gpsshogi::KingXBlocked::eval(const NumEffectState &state) const
{
  int val = 0;
  const Piece black_king = state.getKingPiece<BLACK>();
  const Piece white_king = state.getKingPiece<WHITE>();
  if (isBlocked<BLACK>(state, 1))
    val += value(index(state, black_king, 1));
  if (isBlocked<BLACK>(state, -1))
    val += value(index(state, black_king, -1));
  if (isBlocked<WHITE>(state, 1))
    val -= value(index(state, white_king, 1));
  if (isBlocked<WHITE>(state, -1))
    val -= value(index(state, white_king, -1));
  return val;
}

void gpsshogi::KingXBlocked::features(
  const NumEffectState &state,
  double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  CArray<int, 90> feature_count;
  feature_count.fill(0);
  const Piece black_king = state.getKingPiece<BLACK>();
  const Piece white_king = state.getKingPiece<WHITE>();
  if (isBlocked<BLACK>(state, 1))
    ++feature_count[index(state, black_king, 1)];
  if (isBlocked<BLACK>(state, -1))
    ++feature_count[index(state, black_king, -1)];
  if (isBlocked<WHITE>(state, 1))
    --feature_count[index(state, white_king, 1)];
  if (isBlocked<WHITE>(state, -1))
    --feature_count[index(state, white_king, -1)];

  for (size_t i = 0; i < feature_count.size(); ++i)
  {
    if (feature_count[i] != 0)
    {
      diffs.push_back(std::make_pair(offset+i, feature_count[i]));
      value += feature_count[i] * this->value(i);
    }
  }
}

int gpsshogi::KingXBlockedY::index(const NumEffectState &state,
				   Piece king, int diff) const
{
  const int king_x = king.position().x();
  if (king.owner() == BLACK)
  {
    const int king_y = king.position().y();
    const int target_x = (king_x > 5) ? 10 - king_x : king_x;
    int x_diff = diff;
    if (king_x >= 6)
      x_diff = -x_diff;
    return (target_x - 1 + (x_diff == 1 ? 0 : 5)) * 9 + king_y - 1;
  }
  else
  {
    const int king_y = 10 - king.position().y();
    const int target_x = (king_x > 5) ? 10 - king_x : king_x;
    int x_diff = diff;
    if (king_x >= 5)
      x_diff = -x_diff;
    return (target_x - 1 + (x_diff == 1 ? 0 : 5)) * 9 + king_y - 1;
  }
}

void gpsshogi::KingXBothBlocked::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  King8Info black = state.king8Info(BLACK);
  if ((black.liberty() & (DirectionTraits<UL>::mask |
			  DirectionTraits<L>::mask |
			  DirectionTraits<DL>::mask |
			  DirectionTraits<UR>::mask |
			  DirectionTraits<R>::mask |
			  DirectionTraits<DR>::mask)) == 0)
  {
    int x = state.getKingPosition<BLACK>().x();
    if (x > 5)
    {
      x = 10 - x;
    }
    diffs.add(x - 1, 1);
  }

  King8Info white = state.king8Info(WHITE);
  if ((white.liberty() & (DirectionTraits<UL>::mask |
			  DirectionTraits<L>::mask |
			  DirectionTraits<DL>::mask |
			  DirectionTraits<UR>::mask |
			  DirectionTraits<R>::mask |
			  DirectionTraits<DR>::mask)) == 0)
  {
    int x = state.getKingPosition<WHITE>().x();
    if (x > 5)
    {
      x = 10 - x;
    }
    diffs.add(x - 1, -1);
  }
}

void gpsshogi::KingXBothBlockedY::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  King8Info black = state.king8Info(BLACK);
  if ((black.liberty() & (DirectionTraits<UL>::mask |
			  DirectionTraits<L>::mask |
			  DirectionTraits<DL>::mask |
			  DirectionTraits<UR>::mask |
			  DirectionTraits<R>::mask |
			  DirectionTraits<DR>::mask)) == 0)
  {
    const Position pos = state.getKingPosition<BLACK>();
    int x = pos.x();
    const int y = pos.y();
    if (x > 5)
    {
      x = 10 - x;
    }
    diffs.add((y - 1) * 5 + x - 1, 1);
  }

  King8Info white = state.king8Info(WHITE);
  if ((white.liberty() & (DirectionTraits<UL>::mask |
			  DirectionTraits<L>::mask |
			  DirectionTraits<DL>::mask |
			  DirectionTraits<UR>::mask |
			  DirectionTraits<R>::mask |
			  DirectionTraits<DR>::mask)) == 0)
  {
    const Position pos = state.getKingPosition<WHITE>();
    int x = pos.x();
    const int y = 10 - pos.y();
    if (x > 5)
    {
      x = 10 - x;
    }
    diffs.add((y - 1) * 5 + x - 1, -1);
  }
}


void gpsshogi::KingXBlocked3::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  King8Info black = state.king8Info(BLACK);
  if ((black.liberty() & (DirectionTraits<UL>::mask |
			  DirectionTraits<L>::mask |
			  DirectionTraits<DL>::mask)) == 0)
  {
    diffs.add(
      index<BLACK>(state.getKingPosition<BLACK>(),
		   true,
		   (black.liberty() & DirectionTraits<U>::mask) == 0,
		   (black.liberty() & DirectionTraits<UR>::mask) == 0,
		   (black.liberty() & DirectionTraits<R>::mask) == 0),
      1);
  }
  if ((black.liberty() & (DirectionTraits<UR>::mask |
			  DirectionTraits<R>::mask |
			  DirectionTraits<DR>::mask)) == 0)
  {
    diffs.add(
      index<BLACK>(state.getKingPosition<BLACK>(),
		   false,
		   (black.liberty() & DirectionTraits<U>::mask) == 0,
		   (black.liberty() & DirectionTraits<UL>::mask) == 0,
		   (black.liberty() & DirectionTraits<L>::mask) == 0),
      1);
  }
  King8Info white = state.king8Info(WHITE);
  if ((white.liberty() & (DirectionTraits<UL>::mask |
			  DirectionTraits<L>::mask |
			  DirectionTraits<DL>::mask)) == 0)
  {
    diffs.add(
      index<WHITE>(state.getKingPosition<WHITE>(),
		   true,
		   (white.liberty() & DirectionTraits<U>::mask) == 0,
		   (white.liberty() & DirectionTraits<UR>::mask) == 0,
		   (white.liberty() & DirectionTraits<R>::mask) == 0),
      -1);
  }
  if ((white.liberty() & (DirectionTraits<UR>::mask |
			  DirectionTraits<R>::mask |
			  DirectionTraits<DR>::mask)) == 0)
  {
    diffs.add(
      index<WHITE>(state.getKingPosition<WHITE>(),
		   false,
		   (white.liberty() & DirectionTraits<U>::mask) == 0,
		   (white.liberty() & DirectionTraits<UL>::mask) == 0,
		   (white.liberty() & DirectionTraits<L>::mask) == 0),
      -1);
  }
}

void gpsshogi::KingXBlocked3Y::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  King8Info black = state.king8Info(BLACK);
  if ((black.liberty() & (DirectionTraits<UL>::mask |
			  DirectionTraits<L>::mask |
			  DirectionTraits<DL>::mask)) == 0)
  {
    diffs.add(
      index<BLACK>(state.getKingPosition<BLACK>(),
		   true,
		   (black.liberty() & DirectionTraits<U>::mask) == 0,
		   (black.liberty() & DirectionTraits<UR>::mask) == 0,
		   (black.liberty() & DirectionTraits<R>::mask) == 0),
      1);
  }
  if ((black.liberty() & (DirectionTraits<UR>::mask |
			  DirectionTraits<R>::mask |
			  DirectionTraits<DR>::mask)) == 0)
  {
    diffs.add(
      index<BLACK>(state.getKingPosition<BLACK>(),
		   false,
		   (black.liberty() & DirectionTraits<U>::mask) == 0,
		   (black.liberty() & DirectionTraits<UL>::mask) == 0,
		   (black.liberty() & DirectionTraits<L>::mask) == 0),
      1);
  }
  King8Info white = state.king8Info(WHITE);
  if ((white.liberty() & (DirectionTraits<UL>::mask |
			  DirectionTraits<L>::mask |
			  DirectionTraits<DL>::mask)) == 0)
  {
    diffs.add(
      index<WHITE>(state.getKingPosition<WHITE>(),
		   true,
		   (white.liberty() & DirectionTraits<U>::mask) == 0,
		   (white.liberty() & DirectionTraits<UR>::mask) == 0,
		   (white.liberty() & DirectionTraits<R>::mask) == 0),
      -1);
  }
  if ((white.liberty() & (DirectionTraits<UR>::mask |
			  DirectionTraits<R>::mask |
			  DirectionTraits<DR>::mask)) == 0)
  {
    diffs.add(
      index<WHITE>(state.getKingPosition<WHITE>(),
		   false,
		   (white.liberty() & DirectionTraits<U>::mask) == 0,
		   (white.liberty() & DirectionTraits<UL>::mask) == 0,
		   (white.liberty() & DirectionTraits<L>::mask) == 0),
      -1);
  }
}


int gpsshogi::AnagumaEmpty::index(const NumEffectState &state,
				  Position king, Position target)
{
  return std::abs(king.x() - target.x()) + std::abs(king.y() - target.y()) * 2;
}

int gpsshogi::AnagumaEmpty::eval(const NumEffectState &state) const
{
  int result = 0;
  CArray<int, DIM> feature_count;
  feature_count.fill(0);
  featureOne<BLACK>(state, feature_count);
  featureOne<WHITE>(state, feature_count);

  for (size_t i = 0; i < feature_count.size(); ++i)
  {
    if (feature_count[i] != 0)
    {
      result += feature_count[i] * this->value(i);
    }
  }
  return result;
}

template <osl::Player Defense>
void gpsshogi::AnagumaEmpty::featureOne(const NumEffectState &state,
					CArray<int, DIM> &features) const
{
  const Position king = state.getKingPosition<Defense>();
  if ((king.x() == 1 || king.x() == 9) &&
      ((Defense == BLACK && king.y() == 9) ||
       (Defense == WHITE && king.y() == 1)))
  {
    const int x = (king.x() == 1 ? 2 : 8);
    const int y = (Defense == BLACK ? 8 : 2);
    if (state.getPieceAt(Position(king.x(), y)).isEmpty())
      features[index(state, king, Position(king.x(), y))] +=
	PlayerTraits<Defense>::offsetMul;
    if (state.getPieceAt(Position(x, y)).isEmpty())
      features[index(state, king, Position(x, y))] +=
	PlayerTraits<Defense>::offsetMul;
    if (state.getPieceAt(Position(x, king.y())).isEmpty())
      features[index(state, king, Position(x, king.y()))] +=
	PlayerTraits<Defense>::offsetMul;
  }
}

void gpsshogi::AnagumaEmpty::features(
  const NumEffectState &state,
  double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  CArray<int, DIM> feature_count;
  feature_count.fill(0);
  featureOne<BLACK>(state, feature_count);
  featureOne<WHITE>(state, feature_count);

  for (size_t i = 0; i < feature_count.size(); ++i)
  {
    if (feature_count[i] != 0)
    {
      diffs.push_back(std::make_pair(offset+i, feature_count[i]));
      value += feature_count[i] * this->value(i);
    }
  }
}

void gpsshogi::AnagumaEmpty::showSummary(std::ostream &os) const
{
  os << name();
  for (size_t i = 0; i < DIM; ++i)
  {
    os << " " << value(i);
  }
  os << std::endl;
}


void gpsshogi::
PieceKingRelativeNoSupport::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  const CArray<Position,2> kings = {{ 
      state.getKingPosition(BLACK),
      state.getKingPosition(WHITE),
    }};

  PieceMask black = (~state.effectedMask(BLACK)) & state.getOnBoardMask(BLACK);
  black.reset(state.getKingPiece<BLACK>().number());
  while (black.any())
  {
    const osl::Piece piece = state.getPieceOf(black.takeOneBit());
    const int index_attack = index(BLACK, kings[WHITE],
				   piece);
    const int index_defense = index(BLACK, kings[BLACK],
				    piece) + ONE_DIM;
    diffs.add(index_attack, 1);
    diffs.add(index_defense, 1);
  }

  PieceMask white = (~state.effectedMask(WHITE)) & state.getOnBoardMask(WHITE);
  white.reset(state.getKingPiece<WHITE>().number());
  while (white.any())
  {
    const osl::Piece piece = state.getPieceOf(white.takeOneBit());
    const int index_attack = index(WHITE, kings[BLACK],
				   piece);
    const int index_defense = index(WHITE, kings[WHITE],
				    piece) + ONE_DIM;
    diffs.add(index_attack, -1);
    diffs.add(index_defense, -1);
  }
}
void gpsshogi::
PieceKingRelativeNoSupport::featuresOne(
  const NumEffectState &state,
  features_one_t &out) const
{
  const CArray<Position,2> kings = {{ 
      state.getKingPosition(BLACK),
      state.getKingPosition(WHITE),
    }};
  CArray<IndexCacheI<160>,2> diffs;

  PieceMask black = (~state.effectedMask(BLACK)) & state.getOnBoardMask(BLACK);
  black.reset(state.getKingPiece<BLACK>().number());
  while (black.any())
  {
    const osl::Piece piece = state.getPieceOf(black.takeOneBit());
    const int index_attack = index(BLACK, kings[WHITE],
				   piece);
    const int index_defense = index(BLACK, kings[BLACK],
				    piece) + ONE_DIM;
    diffs[0].add(index_attack, 1);
    diffs[1].add(index_defense, 1);
  }

  PieceMask white = (~state.effectedMask(WHITE)) & state.getOnBoardMask(WHITE);
  white.reset(state.getKingPiece<WHITE>().number());
  while (white.any())
  {
    const osl::Piece piece = state.getPieceOf(white.takeOneBit());
    const int index_attack = index(WHITE, kings[BLACK],
				   piece);
    const int index_defense = index(WHITE, kings[WHITE],
				    piece) + ONE_DIM;
    diffs[0].add(index_attack, -1);
    diffs[1].add(index_defense, -1);
  }
  diffs[0].uniqWrite(out);
  diffs[1].uniqWrite(out);
}

void gpsshogi::PtypeYYFeatures::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  const CArray<Position,2> kings = {{ 
      state.getKingPosition(BLACK),
      state.getKingPosition(WHITE),
    }};
  for (int i = 0; i < Piece::SIZE; ++i)
  {
    const Piece p = state.getPieceOf(i);
    if (!p.isOnBoard())
      continue;
    diffs.add(index<BLACK>(p, kings[BLACK]), 1);
    diffs.add(index<WHITE>(p, kings[WHITE]), -1);
  }
}

template <int N>
osl::misc::CArray<int, N> gpsshogi::PtypeYYFeatures::evalWithUpdateMulti(
  const NumEffectState& state,
  Move moved,
  const CArray<int, N> &last_values, const Weights& w)
{
  if (moved.isPass())
    return last_values;
  assert(moved.ptype() != KING);
  CArray<int, N> result = last_values;
  const size_t dim = DIM;
  if (!moved.isDrop())
  {
    const int index_black = index<BLACK>(moved.oldPtypeO(), moved.from(),
					 state.getKingPosition<BLACK>());
    const int index_white = index<WHITE>(moved.oldPtypeO(), moved.from(),
					 state.getKingPosition<WHITE>());
    for (int i=0; i<N; ++i)
      result[i] -= ((w.value(index_black+i*dim) - w.value(index_white+i*dim)) *
		    (moved.player() == BLACK ? 1 : 1));
  }
  Ptype captured = moved.capturePtype();
  if (captured != PTYPE_EMPTY)
  {
    const PtypeO ptypeO = newPtypeO(alt(moved.player()), captured);
    const int index_black = index<BLACK>(ptypeO, moved.to(),
					 state.getKingPosition<BLACK>());
    const int index_white = index<WHITE>(ptypeO, moved.to(),
					 state.getKingPosition<WHITE>());
    for (int i=0; i<N; ++i)
      result[i] -= ((w.value(index_black+i*dim) - w.value(index_white+i*dim)) *
		    (moved.player() == BLACK ? 1 : 1));
  }

  {
    const int index_black = index<BLACK>(moved.ptypeO(), moved.to(),
					 state.getKingPosition<BLACK>());
    const int index_white = index<WHITE>(moved.ptypeO(), moved.to(),
					 state.getKingPosition<WHITE>());
    for (int i=0; i<N; ++i)
      result[i] += ((w.value(index_black+i*dim) - w.value(index_white+i*dim)) *
		    (moved.player() == BLACK ? 1 : 1));
  }
  return result;
}
osl::misc::CArray<int, 2> gpsshogi::PtypeYY::evalWithUpdateBoth(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 2> &last_values) const
{
  if (moved.isPass())
    return last_values;
  if (moved.ptype() == KING)
  {
    return evalBoth(state);
  }
  return PtypeYYFeatures::evalWithUpdateMulti<2>(state, moved, last_values, *this);
}
osl::misc::CArray<int, 3> gpsshogi::PtypeYYTri::evalWithUpdateTri(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 3> &last_values) const
{
  if (moved.isPass())
    return last_values;
  if (moved.ptype() == KING)
  {
    return evalTri(state);
  }
  return PtypeYYFeatures::evalWithUpdateMulti<3>(state, moved, last_values, *this);
}
osl::misc::CArray<int, 4> gpsshogi::PtypeYYQuad::evalWithUpdateQuad(
  const NumEffectState& state,
  Move moved,
  const CArray<int, 4> &last_values) const
{
  if (moved.isPass())
    return last_values;
  if (moved.ptype() == KING)
  {
    return evalQuad(state);
  }
  return PtypeYYFeatures::evalWithUpdateMulti<4>(state, moved, last_values, *this);
}


void gpsshogi::King3Pieces::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

template <osl::Player King>
void gpsshogi::King3Pieces::featuresKing(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  const int weight = (King == BLACK ? 1 : -1);
  const Position king = state.getKingPosition<King>();
  diffs.add(
    index(King,
	  state.getPieceAt(Board_Table.nextPosition(King, king, U)).ptypeO(),
	  state.getPieceAt(Board_Table.nextPosition(King, king, D)).ptypeO(),
	  VERTICAL), weight);
  diffs.add(
    index(King,
	  state.getPieceAt(Board_Table.nextPosition(King, king, L)).ptypeO(),
	  state.getPieceAt(Board_Table.nextPosition(King, king, R)).ptypeO(),
	  HORIZONTAL), weight);
  diffs.add(
    index(King,
	  state.getPieceAt(Board_Table.nextPosition(King, king, UL)).ptypeO(),
	  state.getPieceAt(Board_Table.nextPosition(King, king, DR)).ptypeO(),
	  DIAGONAL), weight);
  diffs.add(
    index(King,
	  state.getPieceAt(Board_Table.nextPosition(King, king, UR)).ptypeO(),
	  state.getPieceAt(Board_Table.nextPosition(King, king, DL)).ptypeO(),
	  DIAGONAL), weight);
}

void gpsshogi::King3PiecesXY::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

template <osl::Player King>
void gpsshogi::King3PiecesXY::featuresKing(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  const int weight = (King == BLACK ? 1 : -1);
  const Position king = state.getKingPosition<King>();
  diffs.add(
    indexX(King, king,
	   state.getPieceAt(Board_Table.nextPosition(King, king, U)).ptypeO(),
	   state.getPieceAt(Board_Table.nextPosition(King, king, D)).ptypeO(),
	   VERTICAL), weight);
  diffs.add(
    indexX(King, king,
	   state.getPieceAt(Board_Table.nextPosition(King, king, L)).ptypeO(),
	   state.getPieceAt(Board_Table.nextPosition(King, king, R)).ptypeO(),
	   HORIZONTAL), weight);
  diffs.add(
    indexX(King, king,
	   state.getPieceAt(Board_Table.nextPosition(King, king, UL)).ptypeO(),
	   state.getPieceAt(Board_Table.nextPosition(King, king, DR)).ptypeO(),
	   DIAGONAL), weight);
  diffs.add(
    indexX(King, king,
	   state.getPieceAt(Board_Table.nextPosition(King, king, UR)).ptypeO(),
	   state.getPieceAt(Board_Table.nextPosition(King, king, DL)).ptypeO(),
	   DIAGONAL), weight);
  diffs.add(
    indexY(King, king,
	   state.getPieceAt(Board_Table.nextPosition(King, king, U)).ptypeO(),
	   state.getPieceAt(Board_Table.nextPosition(King, king, D)).ptypeO(),
	   VERTICAL), weight);
  diffs.add(
    indexY(King, king,
	   state.getPieceAt(Board_Table.nextPosition(King, king, L)).ptypeO(),
	   state.getPieceAt(Board_Table.nextPosition(King, king, R)).ptypeO(),
	   HORIZONTAL), weight);
  diffs.add(
    indexY(King, king,
	   state.getPieceAt(Board_Table.nextPosition(King, king, UL)).ptypeO(),
	   state.getPieceAt(Board_Table.nextPosition(King, king, DR)).ptypeO(),
	   DIAGONAL), weight);
  diffs.add(
    indexY(King, king,
	   state.getPieceAt(Board_Table.nextPosition(King, king, UR)).ptypeO(),
	   state.getPieceAt(Board_Table.nextPosition(King, king, DL)).ptypeO(),
	   DIAGONAL), weight);
}

template <osl::Player Defense, osl::Ptype PTYPE>
void gpsshogi::GoldAndSilverNearKing::countPiece(const NumEffectState &state,
						 CArray<int, 3> &out) const
{
  const Position king = state.getKingPosition<Defense>();
  for (int i = PtypeTraits<PTYPE>::indexMin;
       i < PtypeTraits<PTYPE>::indexLimit;
       ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.isOnBoard() && piece.owner() == Defense)
    {
      const Position pos = piece.position();
      const int y_diff = std::abs(pos.y() - king.y());
      const int x_diff = std::abs(pos.x() - king.x());
      if (y_diff <= 2 && x_diff <= 3)
      {
	++out[std::max(x_diff, y_diff) - 1];
      }
    }
  }
}

template <osl::Player Defense>
void gpsshogi::GoldAndSilverNearKing::featuresKing(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  CArray<int, 3> count;
  count.fill(0);
  countPiece<Defense, GOLD>(state, count);
  countPiece<Defense, SILVER>(state, count);
  int total = 0;
  for (size_t i = 0; i < count.size(); ++i)
  {
    total += count[i];
    if (total != 0)
    {
      diffs.add(index<Defense>(state.getKingPosition<Defense>(), i, total),
		Defense == BLACK ? 1 : -1);
    }
  }
}

void gpsshogi::GoldAndSilverNearKing::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

template <osl::Player P>
void gpsshogi::KingMobility::
featuresKing(const NumEffectState &state,
	    IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  const Position king = state.getKingPosition<P>();
  const int weight = (P == BLACK ? 1 : -1);
  if (P == BLACK)
  {
    diffs.add(index<BLACK, UL>(king, state.kingMobilityAbs(P, UL), 0), weight);
    diffs.add(index<BLACK, U>(king, state.kingMobilityAbs(P, U), 1), weight);
    diffs.add(index<BLACK, UR>(king, state.kingMobilityAbs(P, UR), 2), weight);
    diffs.add(index<BLACK, L>(king, state.kingMobilityAbs(P, L), 3), weight);
    diffs.add(index<BLACK, R>(king, state.kingMobilityAbs(P, R), 4), weight);
    diffs.add(index<BLACK, DL>(king, state.kingMobilityAbs(P, DL), 5), weight);
    diffs.add(index<BLACK, D>(king, state.kingMobilityAbs(P, D), 6), weight);
    diffs.add(index<BLACK, DR>(king, state.kingMobilityAbs(P, DR), 7), weight);
  }
  else
  {
    diffs.add(index<WHITE, UL>(king, state.kingMobilityAbs(P, UL), 7), weight);
    diffs.add(index<WHITE, U>(king, state.kingMobilityAbs(P, U), 6), weight);
    diffs.add(index<WHITE, UR>(king, state.kingMobilityAbs(P, UR), 5), weight);
    diffs.add(index<WHITE, L>(king, state.kingMobilityAbs(P, L), 4), weight);
    diffs.add(index<WHITE, R>(king, state.kingMobilityAbs(P, R), 3), weight);
    diffs.add(index<WHITE, DL>(king, state.kingMobilityAbs(P, DL), 2), weight);
    diffs.add(index<WHITE, D>(king, state.kingMobilityAbs(P, D), 1), weight);
    diffs.add(index<WHITE, DR>(king, state.kingMobilityAbs(P, DR), 0), weight);
  }
}

void gpsshogi::KingMobility::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

template <osl::Player P>
void gpsshogi::KingMobilitySum::
featuresKing(const NumEffectState &state,
	    IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  const Position king = state.getKingPosition<P>();
  const int weight = (P == BLACK ? 1 : -1);
  int sum = 0;
  for (int i = UL; i <= DR; ++i)
  {
    const Direction dir = static_cast<Direction>(i);
    const Position end = state.kingMobilityAbs(P, dir);
    sum += ((dir == L || dir == R) ? std::abs(king.x() - end.x()) :
	    std::abs(king.y() - end.y()));
  }
  diffs.add(index<P>(king, sum), weight);
}

void gpsshogi::KingMobilitySum::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

template <osl::Player P>
void gpsshogi::King25BothSide::
featuresKing(const NumEffectState &state,
	    IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  const int weight = (P == BLACK ? 1 : -1);
  CArray<int, 5> effects;
  for (int i = 0; i < effects.size(); ++i)
  {
    effects[i] = effectVertical<P>(state, i);
  }
  for (int i = 0; i <= 2; i++)
  {
    for (int j = 2; j <= 4; j++)
    {
      if (i == 2 && j ==2)
	continue;
      const int second = i == 2 ? j - 1 : j;
      diffs.add(index(effects[i], effects[j], i * 3 + second - 2), weight);
    }
  }
}

void gpsshogi::King25BothSide::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

template <osl::Player P>
void gpsshogi::King25BothSideY::
featuresKing(const NumEffectState &state,
	    IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  const int weight = (P == BLACK ? 1 : -1);
  CArray<int, 5> effects;
  for (int i = 0; i < effects.size(); ++i)
  {
    effects[i] = effectVertical<P>(state, i);
  }
  for (int i = 0; i <= 2; i++)
  {
    for (int j = 2; j <= 4; j++)
    {
      if (i == 2 && j ==2)
	continue;
      const int second = i == 2 ? j - 1 : j;
      diffs.add(index<P>(state.getKingPosition<P>(),
			 effects[i], effects[j], i * 3 + second - 2), weight);
    }
  }
}

void gpsshogi::King25BothSideY::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

template <osl::Player P>
void gpsshogi::King25BothSideX::
featuresKing(const NumEffectState &state,
	    IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  const int weight = (P == BLACK ? 1 : -1);
  CArray<int, 5> effects;
  for (int i = 0; i < effects.size(); ++i)
  {
    effects[i] = effectVertical<P>(state, i);
  }
  for (int i = 0; i <= 2; i++)
  {
    for (int j = 2; j <= 4; j++)
    {
      if (i == 2 && j ==2)
	continue;
      diffs.add(index<P>(state.getKingPosition<P>(),
			 effects[i], effects[j], i, j), weight);
    }
  }
}

void gpsshogi::King25BothSideX::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

template <osl::Ptype MajorPiece>
template <osl::Player P>
void gpsshogi::KingMobilityWithMajor<MajorPiece>::
featuresKing(const NumEffectState &state,
	    IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  assert(MajorPiece == ROOK || MajorPiece == BISHOP);
  const Position king = state.getKingPosition<P>();
  const int weight = (P == BLACK ? 1 : -1);
  if (!state.hasPieceOnStand<MajorPiece>(alt(P)))
    return;
  if (P == BLACK)
  {
    diffs.add(index<BLACK, UL>(king, state.kingMobilityAbs(P, UL), 0), weight);
    diffs.add(index<BLACK, U>(king, state.kingMobilityAbs(P, U), 1), weight);
    diffs.add(index<BLACK, UR>(king, state.kingMobilityAbs(P, UR), 2), weight);
    diffs.add(index<BLACK, L>(king, state.kingMobilityAbs(P, L), 3), weight);
    diffs.add(index<BLACK, R>(king, state.kingMobilityAbs(P, R), 4), weight);
    diffs.add(index<BLACK, DL>(king, state.kingMobilityAbs(P, DL), 5), weight);
    diffs.add(index<BLACK, D>(king, state.kingMobilityAbs(P, D), 6), weight);
    diffs.add(index<BLACK, DR>(king, state.kingMobilityAbs(P, DR), 7), weight);
  }
  else
  {
    diffs.add(index<WHITE, UL>(king, state.kingMobilityAbs(P, UL), 7), weight);
    diffs.add(index<WHITE, U>(king, state.kingMobilityAbs(P, U), 6), weight);
    diffs.add(index<WHITE, UR>(king, state.kingMobilityAbs(P, UR), 5), weight);
    diffs.add(index<WHITE, L>(king, state.kingMobilityAbs(P, L), 4), weight);
    diffs.add(index<WHITE, R>(king, state.kingMobilityAbs(P, R), 3), weight);
    diffs.add(index<WHITE, DL>(king, state.kingMobilityAbs(P, DL), 2), weight);
    diffs.add(index<WHITE, D>(king, state.kingMobilityAbs(P, D), 1), weight);
    diffs.add(index<WHITE, DR>(king, state.kingMobilityAbs(P, DR), 0), weight);
  }
}

template <osl::Ptype MajorPiece>
void gpsshogi::KingMobilityWithMajor<MajorPiece>::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

template <osl::Player Defense, osl::Ptype PTYPE>
void gpsshogi::
GoldAndSilverNearKingCombination::countPiece(const NumEffectState &state,
					     CArray<int, 3> &out) const
{
  const Position king = state.getKingPosition<Defense>();
  for (int i = PtypeTraits<PTYPE>::indexMin;
       i < PtypeTraits<PTYPE>::indexLimit;
       ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.isOnBoard() && piece.owner() == Defense)
    {
      const Position pos = piece.position();
      const int y_diff = std::abs(pos.y() - king.y());
      const int x_diff = std::abs(pos.x() - king.x());
      if (y_diff <= 2 && x_diff <= 3)
      {
	++out[std::max(x_diff, y_diff) - 1];
      }
    }
  }
}

template <osl::Player Defense>
void gpsshogi::GoldAndSilverNearKingCombination::featuresKing(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  CArray<int, 3> count;
  count.fill(0);
  countPiece<Defense, GOLD>(state, count);
  countPiece<Defense, SILVER>(state, count);
  diffs.add(index<Defense>(state.getKingPosition<Defense>(),
			   std::min(5, count[0]),
			   std::min(5, count[1]),
			   std::min(5, count[2])),
	    Defense == BLACK ? 1 : -1);
}

void gpsshogi::GoldAndSilverNearKingCombination::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

namespace gpsshogi
{
  template class KingMobilityWithMajor<ROOK>;
  template class KingMobilityWithMajor<BISHOP>;
}

template <osl::Player P>
void gpsshogi::King25KingMobility::
featuresKing(const NumEffectState &state,
	    IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  const int weight = (P == BLACK ? 1 : -1);
  CArray<int, 5> effects;
  for (int i = 0; i < effects.size(); ++i)
  {
    effects[i] = effectVertical<P>(state, i);
  }
  for (size_t i = 1; i < effects.size(); ++i)
  {
    diffs.add(index(effects[i - 1], effects[i], i - 1), weight);
  }
}

void gpsshogi::King25KingMobility::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

template <osl::Player P>
void gpsshogi::King25KingMobilityY::
featuresKing(const NumEffectState &state,
	    IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  const int weight = (P == BLACK ? 1 : -1);
  const Position king = state.getKingPosition<P>();
  CArray<int, 5> effects;
  for (int i = 0; i < effects.size(); ++i)
  {
    effects[i] = effectVertical<P>(state, i);
  }
  for (size_t i = 1; i < effects.size(); ++i)
  {
    diffs.add(index<P>(king, effects[i - 1], effects[i], i - 1), weight);
  }
}

void gpsshogi::King25KingMobilityY::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

template <osl::Player P>
void gpsshogi::King25KingMobilityX::
featuresKing(const NumEffectState &state,
	    IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  const int weight = (P == BLACK ? 1 : -1);
  const Position king = state.getKingPosition<P>();
  CArray<int, 5> effects;
  for (int i = 0; i < effects.size(); ++i)
  {
    effects[i] = effectVertical<P>(state, i);
  }
  for (size_t i = 1; i < effects.size(); ++i)
  {
    diffs.add(index<P>(king, effects[i - 1], effects[i], i - 1), weight);
  }
}

void gpsshogi::King25KingMobilityX::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  featuresKing<BLACK>(state, diffs);
  featuresKing<WHITE>(state, diffs);
}

void gpsshogi::King25Effect3::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &diffs) const
{
  {
    int piece_count, stand_count, attacked_count;
    bool with_knight, stand_with_knight;
    countPieces<BLACK>(state, piece_count, with_knight,
		       stand_count, stand_with_knight, attacked_count);
    diffs.add(index(piece_count, with_knight,
		    stand_count, stand_with_knight, attacked_count),
	      1);
  }
  {
    int piece_count, stand_count, attacked_count;
    bool with_knight, stand_with_knight;
    countPieces<WHITE>(state, piece_count, with_knight,
		       stand_count, stand_with_knight, attacked_count);
    diffs.add(index(piece_count, with_knight,
		    stand_count, stand_with_knight, attacked_count),
	      -1);
  }
}
/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
