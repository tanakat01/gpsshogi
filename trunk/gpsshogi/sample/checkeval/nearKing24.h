/* nearKing24.h
 */
#include "osl/simpleState.h"
#include "osl/pieceStand.h"
#include <iostream>
namespace osl
{
  namespace checkeval
  {
    /**
     * 5x5¶áËµ+Íø¤­+»ý¶ð+¶Ì°ÌÃÖ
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
	MAX_INDEX = DEFENSE_STAND_INDEX + DEFENSE_STAND_SIZE,
      };
      
      PtypeO castle[24];
      bool attack_effect[24];
      Position king_position;
      PieceStand attack_stand, defense_stand;
      Player defender;
      
      NearKing24() {}
      NearKing24(const SimpleState& state, Player defender)
      {
	init(state, defender);
      }
      
      ~NearKing24() {}
      
      void init(const SimpleState& state, const Player defender)
      {
	this->defender = defender;
	set_stands(state);
	set_castle(state);
      }
      void set_stands(const SimpleState& state)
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
      
      void set_castle(const SimpleState& state)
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
      void set_location(const SimpleState& state, int dx, int dy)
      {
	const Offset offset = newOffset(dx, dy);
	const Position target = king_position + offset;
	const int index = offset2index(offset);
	
	if (isOnBoard(target))
	{
	  const Position real_target = positionForBlack(target, defender);
	  castle[index] = 
	    relative_ptypeo(getPtypeO(state.getPieceAt(real_target)));
	  attack_effect[index] = state.hasEffectBy(alt(defender), real_target);
	}
	else
	{
	  castle[index] = PTYPEO_EDGE;
	  attack_effect[index] = false;
	}
      }
      /**
       * ¼éÈ÷Â¦¤òBLACK, ¹¶Êý¤òWHITE¤Ë¤·¤¿ptypeo ¤ËÊÑ´¹.
       * @param pl ¼éÈ÷Â¦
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
	os << (int)n.castle[i] << " " << n.attack_effect[i] << "  ";
      }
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
      return is;
    }
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
