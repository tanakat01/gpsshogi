/* progressAnalyzer.cc
 */
#include "osl/progress/progressAnalyzer.h"
#include <iostream>

osl::progress::
ProgressAnazyzer::ProgressAnazyzer()
  : ratio00("progress00"),
    ratio01("progress01"),
    ratio05("progress05"),
    ratio10("progress10"),
    ratio20("progress20"),
    last_val(20,15,100), last_moves(20,10,50), prevVal(0)
{
}

osl::progress::
ProgressAnazyzer::~ProgressAnazyzer()
{
  std::cout << "progress " << last_val_var.getAverage() 
	    << " " << last_val_var.variance() << "\n";
  last_val.show(std::cout);
  std::cout << "moves " << last_moves_var.getAverage() 
	    << " " << last_moves_var.variance() << "\n";
  last_moves.show(std::cout);
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
