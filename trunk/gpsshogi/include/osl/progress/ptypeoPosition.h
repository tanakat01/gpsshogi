/* ptypeoPosition.h
 */
#ifndef _PROGRESS_PTYPEOPOSITION_H
#define _PROGRESS_PTYPEOPOSITION_H

#include "osl/move.h"
#include "osl/stat/discriminationInstance.h"
#include <boost/scoped_array.hpp>
namespace osl
{
  namespace progress
  {
    /**
     * ptypeo * position に重みがあると考えた場合の進行度
     */
    class PtypeOPosition
    {
      boost::scoped_array<double> weights;
      double val;
    public:
      typedef stat::DiscriminationInstance<4> Instance;

      PtypeOPosition(const char *filename);
      ~PtypeOPosition();
      int getVal() const { return static_cast<int>(val/16); }

      void apply(const Instance& e)
      {
	for (size_t i=0; i<e.size; ++i)
	{
	  if (e.values[i])
	    val += weights[e.indices[i]];
	  else
	    val -= weights[e.indices[i]];
	}
      }
      void apply(Move m)
      {
	// slow implementation
	Instance e;
	diff(m, e);
	apply(e);
      }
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
