/* sparseIRLS.cc
 */
#include "sparseIRLS.h"
#include "gpsshogi/stat/weightRecorder.h"
#include <stdexcept>
#include <iostream>
#include <fstream>
#include <cmath>

gpsshogi::
SparseIRLS::SparseIRLS(const valarray_t& imy, 
		       osl::stat::SparseRegressionMultiplier *iA)
  : my(imy), A(iA)
{
  M.reset(new osl::stat::DiagonalPreconditioner(A->dim()));
}

gpsshogi::
SparseIRLS::~SparseIRLS()
{
}

struct WeightProxy : osl::stat::MatrixMultiplier
{
  osl::stat::SparseRegressionMultiplier *A;
  const double *diag;
  WeightProxy(osl::stat::SparseRegressionMultiplier *iA,
	      const double *id) : A(iA), diag(id)
  {
  }
  void prod(const double *x, double *out) const
  {
    A->prodDiag(diag, x, out);
  }  
  unsigned int dim() const
  {
    return A->dim();
  }
};


int gpsshogi::SparseIRLS::solve_ls(const valarray_t& irls_weight, const valarray_t& b, valarray_t& w, double max_eps) const
{    
  std::valarray<double> diag_inv(A->dim()), xty(A->dim());
  {
    A->computeXtYDiag(&irls_weight[0], &b[0], &xty[0], &diag_inv[0]);
  }
  M->setInverseDiagonals(&diag_inv[0]);
  for (size_t i=0; i<xty.size(); ++i) {
    assert(! std::isnan(xty[i]));
    assert(! std::isnan(diag_inv[i]));
  }

  const int max_loop = 64;
  const double eps = std::min(0.02, max_eps);
  WeightProxy A_proxy(&*A, &irls_weight[0]);
  osl::stat::IterativeLinearSolver solver(A_proxy, &*M, max_loop, eps);
  int err = 0;
  w.resize(A->dim());
  int iterated;
  double tol;

  try {
    err = solver.solve_by_CG(xty, w, &iterated, &tol, false);
  }
  catch (std::runtime_error& e) {
    std::cerr << e.what() << std::endl;
    err = 1;
  }

  std::cerr << "  cg " << err << " " << iterated << " " << tol;
  return err;
}

void gpsshogi::SparseIRLS::solve(valarray_t& out, int max_iter)
{
  if (out.size() != A->dim())
    out.resize(A->dim());
  valarray_t next_y = my;
  double last_mse = 1;
  valarray_t w = out;
  valarray_t weight(1.0, my.size());
  for (int i=0; i<max_iter; ++i) {
    std::cerr << "  iter " << i;
    if (i != 0 || (out.min() == 0.0 && out.max() == 0.0)) {
      int error = solve_ls(weight, next_y, w, last_mse);
      if (error > 1) {
	std::cerr << "cg failed " << error << "\n";
	break;
      }
#if 0
      for (size_t i=0; i<std::min((size_t)20, w.size()); ++i) {
	std::cerr << "  " << w[i] << "\n";
      }
#endif
    }
    valarray_t z(my.size()), p;
    A->prodRaw(&w[0], &z[0]);
    link_g(z, p);
    double mse = pow(my - p, 2).sum()/my.size();
    std::cerr << "  mse " << mse << "\n";
    if (mse <= last_mse)
      out = w;
    const double eps = 0.0001;
    if (mse < 1e-8 || mse + eps > last_mse)
      break;

    last_mse = mse;
    weight = p * (1.0 - p);
    next_y = z + (my - p) / weight;
    for (size_t i=0; i<next_y.size(); ++i) {
      if (! std::isnormal(next_y[i])) {
	if (weight[i])
	  std::cerr << "nan/inf? " << i << " " << next_y[i]
		    << " z " << z[i] << " p " << p[i] << " weight " << weight[i] << " z " << z[i] << " next_y " << next_y[i]
		    << "\n";
	weight[i] = 0;
	next_y[i] = 0;
      }
      assert(! std::isnan(next_y[i]));
      assert(! std::isinf(next_y[i]));
    }
#if 0
    for (size_t i=0; i<std::min((size_t)20, my.size()); ++i) {
      std::cerr << my[i] << "  " << p[i] << "  " << z[i] << " " << next_y[i] << "\n";
    }
#endif
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
