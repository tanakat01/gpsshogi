/* sparseIRLS.h
 */
#ifndef _SPARSEIRLS_H
#define _SPARSEIRLS_H

#include "osl/stat/iterativeLinearSolver.h"
#include "osl/stat/sparseRegressionMultiplier.h"
#include "osl/stat/diagonalPreconditioner.h"
#include <boost/scoped_ptr.hpp>
#include <valarray>
#include <cmath>

namespace gpsshogi
{
  using namespace osl;

  class SparseIRLS
  {
    typedef std::valarray<double> valarray_t;
    const valarray_t& my;
    stat::SparseRegressionMultiplier *A;    
    boost::scoped_ptr<stat::DiagonalPreconditioner> M;
  public:
    SparseIRLS(const valarray_t& imy, stat::SparseRegressionMultiplier *iA);
    ~SparseIRLS();
    
    void solve(valarray_t& w, int max_iter = 8);

    // g(z) = 1 / (1 + exp(-z))
    static double g(double z) 
    {
	return 1.0 / (1+exp(-z));
    }

    static void link_g(const valarray_t& in, valarray_t& out) 
    {
	out.resize(in.size());
	for (size_t i=0; i<out.size(); ++i)
	    out[i] = g(in[i]);
    }
  private:
    int solve_ls(const valarray_t& irls_weight, const valarray_t& my, valarray_t& w, double eps) const;

  };
}


#endif /* _SPARSEIRLS_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
