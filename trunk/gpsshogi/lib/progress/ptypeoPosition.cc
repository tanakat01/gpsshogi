/* ptypeoPosition.cc
 */
#include "osl/progress/ptypeoPosition.h"
#include <iostream>
#include <iomanip>

osl::progress::
PtypeOPosition::PtypeOPosition(const char *filename)
  : ProgressWeights(maxIndex(), filename)
{
}

osl::progress::
PtypeOPosition::~PtypeOPosition()
{
}

void osl::progress::
PtypeOPosition::show(std::ostream& os) const
{
  for (int i=0; i<PTYPEO_SIZE; ++i)
  {
    const PtypeO ptypeo = static_cast<PtypeO>(i+PTYPEO_MIN);
    assert(isValidPtypeO(ptypeo));
    if (! isPiece(ptypeo))
      continue;
    os << ptypeo << "\n";
    for (int y=1; y<=9; ++y)
    {
      for (int x=1; x<=9; ++x)
      {
	const Position position = newPosition(x,y);
	os << std::fixed << std::setprecision(2) << std::setw(6) 
	   << (adjust*weights[index(ptypeo,position)]) << " ";
      }
      os << "\n";
    }
    os << std::fixed << std::setprecision(2) << std::setw(6) 
       << adjust*weights[index(ptypeo,OFFBOARD)] << " ";
    os << "\n";
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
