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
      int move_id;
      const bool raw_output;
    public:
      explicit ProgressAnazyzer(bool show_raw_output);
      ~ProgressAnazyzer();
      void endRecond(size_t moves);
      void processMove(int newVal);
    };
  } // namespace progress
} // namespace osl


#endif /* _PROGRESS_PROGRESSANALYZER_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
