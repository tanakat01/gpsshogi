/* ptypeRank.cc
 */
#include "osl/progress/ptypeRank.h"
#include <iostream>
#include <iomanip>

osl::progress::
PtypeRank::PtypeRank(const char *filename)
  : ProgressWeights(maxIndex(), filename)
{
}

osl::progress::
PtypeRank::~PtypeRank()
{
}

void osl::progress::
PtypeRank::show(std::ostream& os) const
{
  for (int i=0; i<PTYPE_SIZE; ++i)
  {
    const Ptype ptype = static_cast<Ptype>(i+PTYPE_MIN);
    assert(isValid(ptype));
    if (! isPiece(ptype))
      continue;
    os << ptype << "\n";
    for (int y=1; y<=9; ++y)
    {
      const Position position = newPosition(5,y);
      os << std::fixed << std::setprecision(2) << std::setw(6) 
	 << (adjust*weights[index(newPtypeO(BLACK,ptype),position)]) << " ";
    }
    os << "\n";
    os << std::fixed << std::setprecision(2) << std::setw(6) 
       << adjust*weights[index(newPtypeO(BLACK,ptype),OFFBOARD)] << " ";
    os << "\n";
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
