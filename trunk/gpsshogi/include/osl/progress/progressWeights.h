/* progressWeights.h
 */
#ifndef _PROGRESS_PROGRESSWEIGHTS_H
#define _PROGRESS_PROGRESSWEIGHTS_H

#include "osl/stat/discriminationInstance.h"
#include <boost/scoped_array.hpp>
#include <iosfwd>
namespace osl
{
  namespace progress
  {
    /**
     * 重みに基づく進行度
     */
    class ProgressWeights
    {
    protected:
      boost::scoped_array<double> weights;
      double val;
      double initial_value;
    public:
      ProgressWeights(size_t length, const char *filename);
      ~ProgressWeights();
      int getVal(double adjust) const { return static_cast<int>(val*adjust); }
      void reset() { val = initial_value; }

      template <int max_size>
      void apply(const stat::DiscriminationInstance<max_size>& e)
      {
	for (size_t i=0; i<e.size; ++i)
	{
	  if (e.values[i])
	    val += weights[e.indices[i]];
	  else
	    val -= weights[e.indices[i]];
	}
      }
    };
  } // namespace progress
} // namespace osl


#endif /* _PROGRESS_PROGRESSWEIGHTS_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
