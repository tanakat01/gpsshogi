/* ptypeRank.h
 */
#ifndef _PROGRESS_PTYPERANK_H
#define _PROGRESS_PTYPERANK_H

#include "osl/move.h"
#include "osl/progress/progressWeights.h"
#include <iosfwd>
namespace osl
{
  namespace progress
  {
    /**
     * ptype * rank に重みがあると考えた場合の進行度
     */
    class PtypeRank : ProgressWeights
    {
      typedef ProgressWeights base_t;
      static const int adjust = 6;
    public:
      typedef stat::DiscriminationInstance<4> Instance;

      PtypeRank(const char *filename);
      ~PtypeRank();
      int getVal() const { return static_cast<int>(val*adjust); }
      using base_t::reset;
      void apply(Move m)
      {
	// slow implementation
	Instance e;
	diff(m, e);
	base_t::apply(e);
      }
      void show(std::ostream&) const;
      static size_t maxIndex()
      {
	return PTYPE_SIZE * 10;
      }
      static size_t index(PtypeO ptypeo, Position pos)
      {
	const Ptype ptype = getPtype(ptypeo);
	if (pos == OFFBOARD)
	  return ptype;
	  
	const Player player = getOwner(ptypeo);
	int y = getY(pos);
	if (player == WHITE)
	  y = reverseY(y);
	return y * PTYPE_SIZE + ptype;
      }
      static void diff(Move m, Instance& e)
      {
	e.add(index(getOldPtypeO(m), getFrom(m)), false);
	e.add(index(getPtypeO(m), getTo(m)), true);
	if (const Ptype captured = getCapturePtype(m))
	{
	  const Player opponent = alt(getPlayer(m));
	  const PtypeO capturedo = newPtypeO(opponent, captured);
	  e.add(index(capturedo, getTo(m)), false);
	  e.add(index(::osl::captured(capturedo), OFFBOARD), true);
	}
      }
    };
  } // namespace progress
} // namespace osl


#endif /* _PROGRESS_PTYPERANK_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
