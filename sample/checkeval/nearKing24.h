/* nearKing24.h
 */
#ifndef CHECKEVAL_NEARKING24
#define CHECKEVAL_NEARKING24

#include "osl/numEffectState.h"
#include "osl/pieceStand.h"
#include "osl/pieceEval.h"
#include "osl/carray.h"
#include "osl/stl/vector.h"
#include <iostream>
namespace osl
{
  namespace checkeval
  {
    /**
     * 5x5近傍+利き+持駒+玉位置
     */
    struct NearKing24
    {
      enum {
	CASTLE_INDEX = 0,
	CASTLE_SIZE = 24*PTYPEO_SIZE,
	EFFECT_INDEX = CASTLE_INDEX + CASTLE_SIZE,
	EFFECT_SIZE = 24,
	KING_INDEX = EFFECT_INDEX + EFFECT_SIZE,
	KING_SIZE = 81,
	ATTACK_STAND_INDEX = KING_INDEX + KING_SIZE,
	ATTACK_STAND_SIZE = 7,
	DEFENSE_STAND_INDEX = ATTACK_STAND_INDEX + ATTACK_STAND_SIZE,
	DEFENSE_STAND_SIZE = 7,
	MATERIAL_INDEX = DEFENSE_STAND_INDEX + DEFENSE_STAND_SIZE,
	MAX_INDEX = MATERIAL_INDEX + 1,
      };
      
      PtypeO castle[24];
      char attack_effect[24];
      Position king_position;
      PieceStand attack_stand, defense_stand;
      int material_balance;
      Player defender;
      
      NearKing24() {}
      NearKing24(const NumEffectState& state, Player defender)
      {
	init(state, defender);
      }
      
      ~NearKing24() {}
      
      void init(const NumEffectState& state, const Player defender)
      {
	this->defender = defender;
	PieceEval eval(state);
	material_balance = eval.getVal();
	if (defender == BLACK)
	  material_balance = -material_balance;
	set_stands(state);
	set_castle(state);
      }
      void set_stands(const NumEffectState& state)
      {
	const Player attacker = alt(defender);
	attack_stand  = PieceStand();
	defense_stand = PieceStand();
	for (int num=0; num<PIECE_SIZE; num++)
	{
	  if (state.getOffBoardMask(attacker).isSet(num))
	  {
	    attack_stand.add(numTable.getPtype(num));
	  }
	  else if (state.getOffBoardMask(defender).isSet(num))
	  {
	    defense_stand.add(numTable.getPtype(num));
	  }
	}
      }
      
      void set_castle(const NumEffectState& state)
      {
	const Position pos = state.getKingPosition(defender);
	king_position = positionForBlack(pos, defender);
	
	set_location(state,  2, 2);
	set_location(state,  1, 2);
	set_location(state,  0, 2);
	set_location(state, -1, 2);
	set_location(state, -2, 2);
	set_location(state,  2, 1);
	set_location(state,  1, 1);
	set_location(state,  0, 1);
	set_location(state, -1, 1);
	set_location(state, -2, 1);
	set_location(state,  2, 0);
	set_location(state,  1, 0);
	set_location(state, -1, 0);
	set_location(state, -2, 0);
	set_location(state,  2,-1);
	set_location(state,  1,-1);
	set_location(state,  0,-1);
	set_location(state, -1,-1);
	set_location(state, -2,-1);
	set_location(state,  2,-2);
	set_location(state,  1,-2);
	set_location(state,  0,-2);
	set_location(state, -1,-2);
	set_location(state, -2,-2);
      }
      void set_location(const NumEffectState& state, int dx, int dy)
      {
	const Offset offset = newOffset(dx, dy);
	const Position target = king_position + offset;
	const int index = offset2index(offset);
	
	if (isOnBoard(target))
	{
	  const Position real_target = positionForBlack(target, defender);
	  castle[index] = 
	    relative_ptypeo(getPtypeO(state.getPieceAt(real_target)));
	  attack_effect[index] = state.countEffect2(alt(defender), real_target);
	}
	else
	{
	  castle[index] = PTYPEO_EDGE;
	  attack_effect[index] = 0;
	}
      }
      /**
       * 守備側をBLACK, 攻方をWHITEにしたptypeo に変換.
       * @param pl 守備側
       */
      PtypeO relative_ptypeo(PtypeO ptypeo)
      {
	const Ptype ptype = getPtype(ptypeo);
	if (! isPiece(ptype))
	  return ptypeo;
	if (getOwner(ptypeo) == defender)
	  return newPtypeO(BLACK, ptype);
	return newPtypeO(WHITE, ptype);
      }

      static int offset2index(Offset offset)
      {
	switch (offset) {
	case NEW_OFFSET(-2, 2): return  0;
	case NEW_OFFSET(-1, 2): return  1;
	case NEW_OFFSET( 0, 2): return  2;
	case NEW_OFFSET( 1, 2): return  3;
	case NEW_OFFSET( 2, 2): return  4;

	case NEW_OFFSET(-2, 1): return  5;
	case NEW_OFFSET(-1, 1): return  6;
	case NEW_OFFSET( 0, 1): return  7;
	case NEW_OFFSET( 1, 1): return  8;
	case NEW_OFFSET( 2, 1): return  9;

	case NEW_OFFSET(-2, 0): return 10;
	case NEW_OFFSET(-1, 0): return 11;
	case NEW_OFFSET( 1, 0): return 12;
	case NEW_OFFSET( 2, 0): return 13;

	case NEW_OFFSET(-2,-1): return 14;
	case NEW_OFFSET(-1,-1): return 15;
	case NEW_OFFSET(-0,-1): return 16;
	case NEW_OFFSET( 1,-1): return 17;
	case NEW_OFFSET( 2,-1): return 18;

	case NEW_OFFSET(-2,-2): return 19;
	case NEW_OFFSET(-1,-2): return 20;
	case NEW_OFFSET(-0,-2): return 21;
	case NEW_OFFSET( 1,-2): return 22;
	case NEW_OFFSET( 2,-2): return 23;

	default: assert(0);
	}
	return 0;
      }
      static void print_stand(std::ostream& os, PieceStand stand)
      {
	os << stand.get(PAWN) << " ";
	os << stand.get(LANCE) << " ";
	os << stand.get(KNIGHT) << " ";
	os << stand.get(SILVER) << " ";
	os << stand.get(GOLD) << " ";
	os << stand.get(BISHOP) << " ";
	os << stand.get(ROOK) << " ";
      }
      static void input_stand(std::istream& is, PieceStand& stand)
      {
	int val;
	stand  = PieceStand();
	if (is >> val) stand.add(PAWN, val);
	if (is >> val) stand.add(LANCE, val);
	if (is >> val) stand.add(KNIGHT, val);
	if (is >> val) stand.add(SILVER, val);
	if (is >> val) stand.add(GOLD, val);
	if (is >> val) stand.add(BISHOP, val);
	if (is >> val) stand.add(ROOK, val);
      }
      typedef CArray<signed char, NearKing24::MAX_INDEX> instance_t;
      typedef vector<std::pair<int,int> > instance2_t;

      /**
       * 1次のベクトル
       */
      instance_t make_instance() const
      {
	instance_t a = {0};
	for (int i=0; i<24; ++i)
	{
	  const PtypeO ptypeo = castle[i];
	  const int castle_index = (ptypeo - PTYPEO_MIN) + i*PTYPEO_SIZE;
	  assert(castle_index < NearKing24::EFFECT_INDEX);
	  a[castle_index] = 1;
	  const int effect_index = NearKing24::EFFECT_INDEX + i;
	  assert(effect_index < NearKing24::KING_INDEX);
	  a[effect_index] = attack_effect[i];
	}
	const int x = getX(king_position);
	const int y = getY(king_position);
	a[KING_INDEX + (x-1)*9+y-1] = 1;
	a[ATTACK_STAND_INDEX + 0]  = attack_stand.get(PAWN);
	a[ATTACK_STAND_INDEX + 1]  = attack_stand.get(LANCE);
	a[ATTACK_STAND_INDEX + 2]  = attack_stand.get(KNIGHT);
	a[ATTACK_STAND_INDEX + 3]  = attack_stand.get(SILVER);
	a[ATTACK_STAND_INDEX + 4]  = attack_stand.get(GOLD);
	a[ATTACK_STAND_INDEX + 5]  = attack_stand.get(BISHOP);
	a[ATTACK_STAND_INDEX + 6]  = attack_stand.get(ROOK);
	a[DEFENSE_STAND_INDEX + 0] = defense_stand.get(PAWN);
	a[DEFENSE_STAND_INDEX + 1] = defense_stand.get(LANCE);
	a[DEFENSE_STAND_INDEX + 2] = defense_stand.get(KNIGHT);
	a[DEFENSE_STAND_INDEX + 3] = defense_stand.get(SILVER);
	a[DEFENSE_STAND_INDEX + 4] = defense_stand.get(GOLD);
	a[DEFENSE_STAND_INDEX + 5] = defense_stand.get(BISHOP);
	a[DEFENSE_STAND_INDEX + 6] = defense_stand.get(ROOK);
	a[MATERIAL_INDEX] = material_balance;
	return a;
      }
      static double dot_product(const instance_t& a, const double *w)
      {
	double sum = 0;
	for (int i=0; i<NearKing24::MAX_INDEX; ++i)
	  sum += a[i]*w[i];
	return sum;
      }
      /**
       * 2次
       */
      static instance2_t make_instance2(const instance_t& a)
      {
	instance2_t result;
	for (int i=0; i<MAX_INDEX; ++i)
	{
	  if (! a[i])
	    continue;
	  for (int j=i; j<MAX_INDEX; ++j)
	  {
	    if (! a[j])
	      continue;
	    const int index = i*MAX_INDEX+j;
	    const int value = (i==j) ? a[i] : a[i]*a[j];
	    result.push_back(std::make_pair(index, value));
	  }
	}
	return result;
      }
      static double dot_product(const instance2_t& a2, const double *w)
      {
	double sum = 0;
	for (unsigned int i=0; i<a2.size(); ++i)
	  sum += a2[i].second*w[a2[i].first];
	return sum;
      }
      
    };
    inline std::ostream& operator<<(std::ostream& os, const NearKing24& n)
    {
      n.print_stand(os, n.attack_stand);
      os << "\t";
      n.print_stand(os, n.defense_stand);
      os << "\t";
      os << getX(n.king_position) << getY(n.king_position) << "  ";
      for (int i=0; i<24; ++i) 
      {
	os << (int)n.castle[i] << " " << (int)n.attack_effect[i] << "  ";
      }
      os << n.material_balance << " ";
      return os;
    }
    inline std::istream& operator>>(std::istream& is, NearKing24& n)
    {
      n.input_stand(is, n.attack_stand);
      n.input_stand(is, n.defense_stand);
      int xy;
      is >> xy;
      n.king_position = newPosition(xy/10,xy%10);
      for (int i=0; i<24; ++i) 
      {
	int ptypeo, effect;
	is >> ptypeo >> effect;
	n.castle[i] = static_cast<PtypeO>(ptypeo);
	n.attack_effect[i] = effect;
      }
      is >> n.material_balance;
      return is;
    }
  } // namespace checkeval
} // namespace osl

#endif /* CHECKEVAL_NEARKING24 */
/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
