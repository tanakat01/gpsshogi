/* progressWeights.cc
 */
#include "osl/progress/progressWeights.h"
#include <fstream>
#include <iostream>
#include <iomanip>

osl::progress::
ProgressWeights::ProgressWeights(size_t length, const char *filename)
  : weights(new double[length]), val(0.0), initial_value(0.0)
{
  std::ifstream is(filename);
  for (size_t i=0; i<length; ++i)
    is >> weights[i];
  assert(is);
#if 0
  SimpleState state(HIRATE);
  for (int i=0; i<PIECE_SIZE; ++i)
  {
    const Piece p = state.getPieceOf(i);
    initial_value += weights[index(getPtypeO(p), getPosition(p))];
  }
  val = initial_value;
#endif
}

osl::progress::
ProgressWeights::~ProgressWeights()
{
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
