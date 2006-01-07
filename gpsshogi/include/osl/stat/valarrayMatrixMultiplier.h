/* valarrayMatrixMultiplier.h
 */
#ifndef _STAT_VALARRAY_MATRIX_MULTIPLIER_H
#define _STAT_VALARRAY_MATRIX_MULTIPLIER_H

#include "osl/stat/matrixMultiplier.h"
#include "osl/stat/valarrayMatrix.h"
#include <cstddef>

namespace osl
{
  namespace stat
  {
    /**
     */
    class ValarrayMatrixMultiplier : public MatrixMultiplier
    {
    public:
      typedef ValarrayMatrix<double> matrix_t;
    private:
      matrix_t matrix;
    public:
      // CREATORS
      explicit ValarrayMatrixMultiplier(const matrix_t&);
      explicit ValarrayMatrixMultiplier(const char *);
      ~ValarrayMatrixMultiplier();
      // MANIPULATORS
      // ACCESSORS
      void prod(const double *p, double *out) const;
      unsigned int dim() const { return matrix.ncols(); }
    };    
    
  } // namespace stat
} // namespace osl


#endif /* _STAT_VALARRAY_MATRIX_MULTIPLIER_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
