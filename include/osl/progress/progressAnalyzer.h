/* progressAnalyzer.h
 */
#ifndef _PROGRESS_PROGRESSANALYZER_H
#define _PROGRESS_PROGRESSANALYZER_H

#include "osl/stat/ratio.h"
#include "osl/stat/histogram.h"
#include "osl/stat/variance.h"

namespace osl
{
  namespace progress
  {
	
    class ProgressAnazyzer
    {
      stat::Ratio ratio00;
      stat::Ratio ratio01;
      stat::Ratio ratio05;
      stat::Ratio ratio10;
      stat::Ratio ratio20;
      stat::Histogram last_val, last_moves;
      stat::Variance last_val_var, last_moves_var;
      int prevVal;
    public:
      ProgressAnazyzer();
      ~ProgressAnazyzer();
      void endRecond(size_t moves)
      {
	last_val.add(prevVal);
	last_val_var.add(prevVal);
	last_moves.add(moves);
	last_moves_var.add(moves);
	prevVal = 0;
      }
      void processMove(int newVal)
      {
	ratio00.add( newVal     > prevVal);
	ratio01.add( newVal     >=prevVal);
	ratio05.add((newVal+5)  > prevVal);
	ratio10.add((newVal+10) > prevVal);
	ratio20.add((newVal+20) > prevVal);
	prevVal = newVal;
      }
    };
  } // namespace progress
} // namespace osl


#endif /* _PROGRESS_PROGRESSANALYZER_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
