/* progressAnalyzer.cc
 */
#include "osl/progress/progressAnalyzer.h"
#include <iostream>

osl::progress::
ProgressAnazyzer::ProgressAnazyzer(bool show_raw_output)
  : ratio00("progress00"),
    ratio01("progress01"),
    ratio05("progress05"),
    ratio10("progress10"),
    ratio20("progress20"),
    last_val(20,15,100), last_moves(20,10,50), prevVal(0), move_id(0),
    raw_output(show_raw_output)
{
}

osl::progress::
ProgressAnazyzer::~ProgressAnazyzer()
{
  std::cerr << "progress " << last_val_var.getAverage() 
	    << " " << last_val_var.variance() << "\n";
  last_val.show(std::cerr);
  std::cerr << "moves " << last_moves_var.getAverage() 
	    << " " << last_moves_var.variance() << "\n";
  last_moves.show(std::cerr);
}

void osl::progress::
ProgressAnazyzer::endRecond(size_t moves)
{
  last_val.add(prevVal);
  last_val_var.add(prevVal);
  last_moves.add(moves);
  last_moves_var.add(moves);
  prevVal = 0;
  move_id = 0;
  if (raw_output)
    std::cout << "\n\n";
}

void osl::progress::
ProgressAnazyzer::processMove(int newVal)
{
  if (raw_output)
    std::cout << move_id++ << "\t" << prevVal << "\n";
  ratio00.add( newVal     > prevVal);
  ratio01.add( newVal     >=prevVal);
  ratio05.add((newVal+5)  > prevVal);
  ratio10.add((newVal+10) > prevVal);
  ratio20.add((newVal+20) > prevVal);
  prevVal = newVal;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
