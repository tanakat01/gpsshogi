/* sparseIRLS.cc
 */
#include "sparseIRLS.h"
#include "gpsshogi/stat/weightRecorder.h"
#include <stdexcept>
#include <iostream>
#include <fstream>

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

int gpsshogi::SparseIRLS::solve_ls(const valarray_t& b, valarray_t& w) const
{    
  std::valarray<double> diag_inv(A->dim()), xty(A->dim());
  {
    osl::stat::DoubleArrayReader b_proxy(&b[0]);
    A->computeXtY(b_proxy, &xty[0], &diag_inv[0]);
  }
  M->setInverseDiagonals(&diag_inv[0]);

  const int max_loop = 10;
  const double eps = 0.02;
  osl::stat::IterativeLinearSolver solver(*A, &*M, max_loop, eps);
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

void gpsshogi::SparseIRLS::solve(valarray_t& out)
{
  if (out.size() != A->dim())
    out.resize(A->dim());
  valarray_t next_y = my;
  double last_mse = 1;
  valarray_t w = out;
  for (int i=0; i<16; ++i) {
    std::cerr << "  iter " << i;
    if (i != 0 || (out.min() == 0.0 && out.max() == 0.0)) {
      int error = solve_ls(next_y, w);
      if (error) {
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
    const double eps = 0.001;
    if (mse < 1e-8 || mse + eps > last_mse)
      break;

    last_mse = mse;
    valarray_t stddev = sqrt(p * (1.0 - p));
    next_y = z + (my - p) / stddev;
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
