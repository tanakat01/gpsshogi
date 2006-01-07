/* valarrayMatrixMultiplier.cc
 */
#include "osl/stat/valarrayMatrixMultiplier.h"
#include "osl/stat/valarrayMatrixIO.h"
#include <sstream>
#include <cassert>

// CREATORS
osl::stat::
ValarrayMatrixMultiplier::
ValarrayMatrixMultiplier(const matrix_t& m)
  : matrix(m)
{
}

osl::stat::
ValarrayMatrixMultiplier::
ValarrayMatrixMultiplier(const char *m)
{
  std::istringstream is(m);
  is >> matrix;
  assert(is);
}

osl::stat::
ValarrayMatrixMultiplier::~ValarrayMatrixMultiplier()
{
}

// MANIPULATORS
// ACCESSORS

void osl::stat::
ValarrayMatrixMultiplier::prod(const double *x, double *out) const
{
  for (unsigned int i=0; i<matrix.nrows(); ++i)
  {
    out[i] = 0;
    for (unsigned int j=0; j<matrix.ncols(); ++j)
    {
      out[i] += matrix(i,j)*x[j];
    }
  }
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
