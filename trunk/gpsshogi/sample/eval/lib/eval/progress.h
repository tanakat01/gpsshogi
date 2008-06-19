#ifndef _PROGRESS_H
#define _PROGRESS_H

#include "eval/pieceFeature.h"
#include "osl/state/numEffectState.h"
#include "osl/stl/vector.h"

namespace osl
{
  namespace checkmate
  {
    class King8Info;
  }
}

namespace gpsshogi
{
  class ProgressRichEvalBase : public Eval
  {
  protected:
    boost::ptr_vector<EvalComponent> opening;
    boost::ptr_vector<EvalComponent> endgame;
    boost::ptr_vector<EvalComponent> all;
  private:
    size_t dim, max_active;
  protected:
    ProgressRichEvalBase();
    ~ProgressRichEvalBase();
    /** call once in constructor of subclass, after all EvalComponents added */
    void addFinished();
  public:
    int eval(const NumEffectState&) const;
    int newValue(const NumEffectState& new_state, Move moved, int old_value) const;

    bool load(const char *filename);
    void save(const char *filename) const;
    void setWeight(const double*);
    void saveWeight(double*) const;

    int value(size_t index) const {
      for (size_t i=0; i<all.size(); ++i) {
	if (index < all[i].dimension())
	  return all[i].value(index);
	index -= all[i].dimension();
      }
      for (size_t i=0; i<opening.size(); ++i) {
	if (index < opening[i].dimension())
	  return opening[i].value(index);
	index -= opening[i].dimension();
      }
      for (size_t i=0; i<endgame.size(); ++i) {
	if (index < endgame[i].dimension())
	  return endgame[i].value(index);
	index -= endgame[i].dimension();
      }
      assert(0);
      return 0;
    }
    void add(int index, int delta) {
      for (size_t i=0; i<opening.size(); ++i) {
	if (index < (int)opening[i].dimension())
	  return opening[i].add(index, delta);
	index -= opening[i].dimension();
      }
      for (size_t i=0; i<all.size(); ++i) {
	if (index < (int)all[i].dimension())
	  return all[i].add(index, delta);
	index -= all[i].dimension();
      }
      for (size_t i=0; i<endgame.size(); ++i) {
	if (index < (int)endgame[i].dimension())
	  return endgame[i].add(index, delta);
	index -= endgame[i].dimension();
      }
      assert(0);
    }
    
    size_t dimension() const {
      return dim;
    }
    size_t lambdaStart() const { return osl::PTYPE_SIZE; };
    void features(const NumEffectState&, double& value,
		  vector<std::pair<int, double> >&, int) const;
    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    void setRandom();

    size_t maxActive() const;

    int pieceValue(const NumEffectState& state, Piece p) const;
    bool hasPieceValue() const;
    void showEvalSummary(const NumEffectState&) const;
    int pawnValue() const;

    class Stack;
    friend class Stack;
    EvalValueStack *newStack(const NumEffectState& state);
  };

  class ProgressRichEval : public ProgressRichEvalBase
  {
  public:
    ProgressRichEval(int richness);
    ~ProgressRichEval();
  };
  class KProgressRichEval : public ProgressRichEvalBase
  {
  public:
    KProgressRichEval(int richness);
    ~KProgressRichEval();
  };
  
  class ProgressKingTable : public ProgressRichEvalBase
  {
  public:
    ProgressKingTable();
    ~ProgressKingTable() { }
  };

  class ProgressBonus : public EvalComponent
  {
  private:
    int effectValue(const osl::state::NumEffectState &state) const;
  public:
    ProgressBonus() : EvalComponent(1) {
    }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "ProgressBonus"; };
  };

  class PieceKingRelativeBase : public EvalComponent
  {
  protected:
    virtual int distanceIndex(const osl::Player player,
			      const osl::Position king,
			      const osl::Position pos) const = 0;
    virtual int index(const osl::Ptype ptype,
		      int distanceIndex) const = 0;
    int index(const osl::Player player,
	      const osl::Position king,
	      const osl::Position pos,
	      const osl::Ptype ptype) const {
      return  index(ptype, distanceIndex(player, king, pos));
    }
    bool is_attack;
  public:
    PieceKingRelativeBase(int dim, bool attack=true)
      : EvalComponent(dim), is_attack(attack) { }
    int eval(const osl::state::NumEffectState &state) const;
    int evalWithUpdate(const osl::state::NumEffectState &state,
		       osl::Move moved, int last_value) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    int pieceValue(const osl::state::NumEffectState &state,
		   const osl::Piece piece) const;
    size_t maxActive() const { return 38; }
    void showSummary(std::ostream &os) const;
    void showAll(std::ostream& os) const;
  };

  class PieceKingRelative : public PieceKingRelativeBase
  {
  protected:
    int distanceIndex(const osl::Player player,
			      const osl::Position king,
			      const osl::Position pos) const;
    int index(const osl::Ptype ptype,
		      int distanceIndex) const;
  public:
    PieceKingRelative(bool attack=true)
      : PieceKingRelativeBase((osl::PTYPE_MAX - osl::PTYPE_PIECE_MIN + 1) *
			      (17 * 9), attack) { }
    virtual void showAll(std::ostream& os) const;
    const std::string name() const {
      return std::string("PieceKingRelative") +
	(is_attack ? "Attack" : "Defense");
    };
  };

  template <int DIM, bool is_x>
  class PieceKingRelativeAbsBase : public EvalComponent
  {
  protected:
    int index(const NumEffectState &state, const Piece piece) const
    {
      return index(state, piece.ptypeO(), piece.position());
    }
    int index(const NumEffectState &state,
		      const PtypeO ptypeO, const Position position) const;
    bool is_attack;
  public:
    PieceKingRelativeAbsBase(bool attack=true)
      :  EvalComponent(DIM), is_attack(attack) {}
    int eval(const osl::state::NumEffectState &state) const;
    int evalWithUpdate(const osl::state::NumEffectState &state,
		       osl::Move moved, int last_value) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    const std::string name() const { return "PieceKingRelativeAbsBase"; }
    size_t maxActive () const { return 40; }
  };

  class PieceKingRelativeAbsX
    : public PieceKingRelativeAbsBase<((osl::PTYPE_MAX - osl::PTYPE_PIECE_MIN + 1) *
				       5 * 9 * 17), true>
  {
  public:
    PieceKingRelativeAbsX(bool attack=true)
      : PieceKingRelativeAbsBase<((osl::PTYPE_MAX - osl::PTYPE_PIECE_MIN + 1) *
				  5 * 9 * 17), true>(attack) { }
  };

  class PieceKingRelativeAbsY
    : public PieceKingRelativeAbsBase<((osl::PTYPE_MAX - osl::PTYPE_PIECE_MIN + 1) *
				       9 * 9 * 17), false>
  {
  public:
    PieceKingRelativeAbsY(bool attack=true)
      : PieceKingRelativeAbsBase<((osl::PTYPE_MAX - osl::PTYPE_PIECE_MIN + 1) *
				  9 * 9 * 17), false>(attack) { }
  };

  class SimpleAttackKing : public EvalComponent
  {
    int distanceIndex(const osl::Position king,
		      const osl::Position pos) const;
    int index(const osl::Position king,
	      const osl::Position pos,
	      const osl::Ptype ptype) const;
    int index(const osl::Ptype ptype,
	      int distanceIndex) const;
    int pieceValue(const osl::state::NumEffectState &state,
		   const osl::Piece piece) const;
    bool is_attack;
  public:
    SimpleAttackKing(bool attack=true) : EvalComponent(
      (osl::PTYPE_MAX - osl::PTYPE_PIECE_MIN + 1) * (8 - 1 + 1)),
					 is_attack(attack) { }
    int eval(const osl::state::NumEffectState &state) const;
    int evalWithUpdate(const osl::state::NumEffectState &state,
		       osl::Move moved, int last_value) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    void showAll(std::ostream& os) const;
    const std::string name() const;
  };

  class King8EffectBase : public EvalComponent
  {
  public:
    enum EffectState
    {
      NOT_EMPTY = -1,
      NO_EFFECT = 0,
      LESS_EFFECT,
      MORE_EFFECT,
      MORE_EFFECT_KING_ONLY
    };
    King8EffectBase(int dim) : EvalComponent(dim) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    virtual void showSummary(std::ostream &os) const = 0;
  protected:
    virtual EffectState effectState(const NumEffectState &state,
				    const Player defense,
				    const Direction dir) const;
    virtual int index(const Direction dir,
		      EffectState state) const = 0;
    virtual bool isTarget(const osl::checkmate::King8Info &) const {
      return true; }
    virtual const std::string name() const { return "King8EffectBase"; };
  };

  class King8EffectEmptyPosition : public King8EffectBase
  {
  public:
    King8EffectEmptyPosition() : King8EffectBase(8 * 4) { }
    const std::string name() const { return "King8EffectEmptyPosition"; };
    virtual void showSummary(std::ostream &os) const;
  protected:
    virtual int index(const Direction dir,
		      EffectState state) const;
  };

  class King8EffectEmptyPositionDBlocked : public King8EffectEmptyPosition
  {
  public:
    King8EffectEmptyPositionDBlocked() : King8EffectEmptyPosition() { }
    const std::string name() const {
      return "King8EffectEmptyPositionDBlocked";
    };
    static bool isBlocked(const osl::checkmate::King8Info &);
  protected:
    virtual bool isTarget(const osl::checkmate::King8Info &info) const {
      return isBlocked(info);
    }
  };
  class King8EffectEmptyPositionUBlocked : public King8EffectEmptyPosition
  {
  public:
    King8EffectEmptyPositionUBlocked() : King8EffectEmptyPosition() { }
    const std::string name() const {
      return "King8EffectEmptyPositionUBlocked";
    };
    static bool isBlocked(const osl::checkmate::King8Info &);
  protected:
    virtual bool isTarget(const osl::checkmate::King8Info &info) const {
      return isBlocked(info);
    }
  };
  class King8EffectEmptyPositionLBlocked : public King8EffectEmptyPosition
  {
  public:
    King8EffectEmptyPositionLBlocked() : King8EffectEmptyPosition() { }
    const std::string name() const {
      return "King8EffectEmptyPositionLBlocked";
    };
    static bool isBlocked(const osl::checkmate::King8Info &);
  protected:
    virtual bool isTarget(const osl::checkmate::King8Info &info) const {
      return isBlocked(info);
    }
  };
  class King8EffectEmptyPositionRBlocked : public King8EffectEmptyPosition
  {
  public:
    King8EffectEmptyPositionRBlocked() : King8EffectEmptyPosition() { }
    const std::string name() const {
      return "King8EffectEmptyPositionRBlocked";
    };
    static bool isBlocked(const osl::checkmate::King8Info &);
  protected:
    virtual bool isTarget(const osl::checkmate::King8Info &info) const {
      return isBlocked(info);
    }
  };

  class King8EffectDefensePosition : public King8EffectEmptyPosition
  {
  public:
    King8EffectDefensePosition() : King8EffectEmptyPosition() { }
  protected:
    virtual EffectState effectState(const NumEffectState &state,
			    const Player defense,
			    const Direction dir) const;
    const std::string name() const { return "King8EffectDefensePosition"; };
  };

  class King8EffectDefensePositionDBlocked : public King8EffectDefensePosition
  {
  public:
    King8EffectDefensePositionDBlocked() : King8EffectDefensePosition() { }
    const std::string name() const {
      return "King8EffectDefensePositionDBlocked";
    };
  protected:
    virtual bool isTarget(const osl::checkmate::King8Info &info) const {
      return King8EffectEmptyPositionDBlocked::isBlocked(info);
    }
  };
  class King8EffectDefensePositionUBlocked : public King8EffectDefensePosition
  {
  public:
    King8EffectDefensePositionUBlocked() : King8EffectDefensePosition() { }
    const std::string name() const {
      return "King8EffectDefensePositionUBlocked";
    };
  protected:
    virtual bool isTarget(const osl::checkmate::King8Info &info) const {
      return King8EffectEmptyPositionUBlocked::isBlocked(info);
    }
  };
  class King8EffectDefensePositionLBlocked : public King8EffectDefensePosition
  {
  public:
    King8EffectDefensePositionLBlocked() : King8EffectDefensePosition() { }
    const std::string name() const {
      return "King8EffectDefensePositionLBlocked";
    };
  protected:
    virtual bool isTarget(const osl::checkmate::King8Info &info) const {
      return King8EffectEmptyPositionLBlocked::isBlocked(info);
    }
  };
  class King8EffectDefensePositionRBlocked : public King8EffectDefensePosition
  {
  public:
    King8EffectDefensePositionRBlocked() : King8EffectDefensePosition() { }
    const std::string name() const {
      return "King8EffectDefensePositionRBlocked";
    };
  protected:
    virtual bool isTarget(const osl::checkmate::King8Info &info) const {
      return King8EffectEmptyPositionRBlocked::isBlocked(info);
    }
  };

  class King25Effect : public EvalComponent
  {
  private:
    void countEffectAndPieces(const osl::state::NumEffectState &state,
			      const osl::Player attack,
			      int &effect,
			      int &piece) const;
    int index(int effect, int piece_count) const;
    bool is_attack;
  public:
    King25Effect(bool attack=true) : EvalComponent(17 * 128),
				     is_attack(attack) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    size_t maxActive() const { return 2; }
    void showSummary(std::ostream &os) const;
    const std::string name() const {
      return std::string("King25Effect") + (is_attack ? "Attack" : "Defense");
    };
  };

  class King25EffectY : public EvalComponent
  {
  private:
    void countEffectAndPieces(const osl::state::NumEffectState &state,
			      const osl::Player attack,
			      int &effect,
			      int &piece,
			      int & king_y) const;
    int index(int king_y, int effect, int piece_count) const;
    bool is_attack;
  public:
    King25EffectY(bool attack=true) : EvalComponent(17 * 128 * 9),
				      is_attack(attack) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    size_t maxActive() const { return 2; }
    void showAll(std::ostream &os) const;
    const std::string name() const {
      return std::string("King25EffectY") + (is_attack ? "Attack" : "Defense");
    };
  };
}

#endif // _PROGRESS_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
