/* ptypeoPosition.cc
 */
#include "osl/progress/ptypeoPosition.h"
#include <fstream>

osl::progress::
PtypeOPosition::PtypeOPosition(const char *filename)
  : weights(new double[maxIndex()])
{
  std::ifstream is(filename);
  for (size_t i=0; i<maxIndex(); ++i)
    is >> weights[i];
  assert(is);
}

osl::progress::
PtypeOPosition::~PtypeOPosition()
{
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
