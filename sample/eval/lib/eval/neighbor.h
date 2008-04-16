/* neighbor.h
 */
#ifndef _NEIGHBOR_H
#define _NEIGHBOR_H

#include "eval/eval.h"
#include "osl/eval/evalTraits.h"
#include "osl/misc/carray.h"
namespace gpsshogi
{
  using namespace osl;

#if 0
  struct PiecePropertyConcept
  {
    static int dim;
    static int index(const NumEffectState&, PtypeO, Position);
  };
#endif
  struct Identity
  {
    enum { dim = 1 };
    static int index(const NumEffectState&, PtypeO, Position) { return 0; }
  };
  template <class L, class R>
  struct ConceptPair
  {
    enum { dim = L::dim*R::dim };
    static int index(const NumEffectState& state, PtypeO ptypeo, Position position) 
    {
      return L::index(state,ptypeo,position)*R::dim() 
	+ R::index(state,ptypeo,position);
    }
  };
  struct PositionX
  {
    enum { dim = 5 };
    static int index(const NumEffectState&, PtypeO, Position position) 
    {
      return abs(5-position.x());
    }
  };
  struct PositionY
  {
    enum { dim = 9 };
    static int index(const NumEffectState&, PtypeO ptypeo, Position position) 
    {
      return getOwner(ptypeo) == BLACK ? (position.y()-1) : (9-position.y());
    }
  };
  struct DefenseX
  {
    enum { dim = 7 };
    static int index(const NumEffectState& state, PtypeO ptypeo, Position position) 
    {
      const Position king = state.getKingPosition(getOwner(ptypeo));
      return std::min(3, std::max(-3, king.x()-position.x()))*eval::delta(getOwner(ptypeo))+3;
    }
  };
  struct DefenseY
  {
    enum { dim = 7 };
    static int index(const NumEffectState& state, PtypeO ptypeo, Position position) 
    {
      const Position king = state.getKingPosition(getOwner(ptypeo));
      return std::min(3, std::max(-3, king.y()-position.y()))*eval::delta(getOwner(ptypeo))+3;
    }
  };

  template <class Atom>
  struct Size1Property : public Atom
  {
    enum { size = 1 };
    static CArray<int,size> index(const NumEffectState& state, PtypeO ptypeo, Position position) 
    {
      CArray<int,size> ret = {{ Atom::index(state, ptypeo, position) }};
      return ret;
    }
  };
  template <class L, class R>
  struct PropertiUnion
  {
    enum { size = L::size + R::size, dim = L::dim + R::dim };
    static CArray<int,size> index(const NumEffectState& state, PtypeO ptypeo, Position position) 
    {
      CArray<int,L::size> l = L::index(state, ptypeo, position);
      CArray<int,R::size> r = R::index(state, ptypeo, position);
      CArray<int,size> ret;
      std::copy(l.begin(), l.end(), ret.begin());
      std::copy(r.begin(), r.end(), ret.begin()+(int)l.size());
      return ret;
    }
  };
  template <class E0, class E1>
  struct U2 : public PropertiUnion<Size1Property<E0>, Size1Property<E1> >
  {
  };
  template <class E0, class E1, class E2>
  struct U3 : public PropertiUnion<U2<E0,E1>, Size1Property<E2> >
  {
  };
  template <class E0, class E1, class E2, class E3>
  struct U4 : public PropertiUnion<U3<E0,E1,E2>, Size1Property<E3> >
  {
  };
  template <class E0, class E1, class E2, class E3, class E4>
  struct U5 : public PropertiUnion<U4<E0,E1,E2,E3>, Size1Property<E4> >
  {
  };

  template <class PieceProperty>
  class Neighbor : public EvalComponent
  {
    Direction dir1, dir2;
  public:
    enum {
      // self * all
      PAIR_DIM = (PTYPE_MAX+1-PTYPE_PIECE_MIN)*(PTYPE_MAX+1-PTYPE_MIN)*2,
      DIM = PAIR_DIM*PieceProperty::dim,
    }; 
    typedef CArray<int, PieceProperty::size> index_t;

    explicit Neighbor(Direction d1);
    Neighbor(Direction d1, Direction d2);
    ~Neighbor();
    int eval(const NumEffectState&) const;
    int evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;
    size_t maxActive() const;
    
    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    int pieceValue(const NumEffectState& state, Piece p) const;

    static index_t index(Piece, Direction, const NumEffectState& state);
    static index_t index(const NumEffectState& state, PtypeO me, Position me_pos, PtypeO pair);

    int weight(Player owner, index_t index) const
    {
      int sum = 0;
      for (size_t i=0; i<index.size(); ++i)
	sum += values[index[i]];
      return osl::eval::delta(owner) * sum;
    }
  };

  typedef Neighbor<U5<Identity,PositionX,PositionY,DefenseX,DefenseY> > NeighborAll;
}

#endif /* _NEIGHBOR_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:


