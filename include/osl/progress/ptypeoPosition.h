/* ptypeoPosition.h
 */
#ifndef _PROGRESS_PTYPEOPOSITION_H
#define _PROGRESS_PTYPEOPOSITION_H

#include "osl/move.h"
#include "osl/progress/progressWeights.h"
#include <iosfwd>
namespace osl
{
  namespace progress
  {
    /**
     * ptypeo * position に重みがあると考えた場合の進行度
     */
    class PtypeOPosition : ProgressWeights
    {
      typedef ProgressWeights base_t;
      static const int adjust = 6;
    public:
      typedef stat::DiscriminationInstance<4> Instance;

      PtypeOPosition(const char *filename);
      ~PtypeOPosition();
      int getVal() const { return base_t::getVal(adjust); }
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
	return PTYPEO_SIZE * POSITION_SIZE;
      }
      static size_t index(PtypeO ptypeo, Position pos)
      {
	const size_t result = pos*PTYPEO_SIZE + ptypeo - PTYPEO_MIN;
	assert(result < maxIndex());
	return result;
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


#endif /* _PROGRESS_PTYPEOPOSITION_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
