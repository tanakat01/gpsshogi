#include "osl/stat/iterativeLinearSolver.h"
#include "osl/stat/sparseRegressionMultiplier.h"
#include <boost/scoped_array.hpp>
#include <cppunit/TestCase.h>
#include <cppunit/extensions/HelperMacros.h>
#include <valarray>
#include <cassert>
#include <iostream>

using namespace osl;
using namespace osl::stat;

typedef std::valarray<double> valarray_t;
/**
 * テスト用掛け算クラス
 */
class StringMultiplier : public SparseRegressionMultiplier
{
  boost::scoped_array<valarray_t> matrix;
  mutable size_t cur;
  size_t sequence_length;
public:
  StringMultiplier(size_t dim, size_t length, const char *contents)
    : SparseRegressionMultiplier(dim), 
      matrix(new valarray_t[length]), 
      cur(0), sequence_length(length)
  {
    std::istringstream is(contents);
    for (size_t i=0; i<sequence_length; ++i)
    {
      matrix[i].resize(dim);
      for (size_t j=0; j<dim; ++j)
	is >> matrix[i][j];
      assert(is);
    }
  }
  valarray_t xtY(const valarray_t& y)
  {
    return y;
  }
  Preconditioner *preconditioner()
  {
    return 0;
  }
  bool getVectorX(size_t &num_elements, size_t *non_zero_indices, 
		  double *non_zero_values) const
  {
    num_elements = dim();
    for (size_t i=0; i<num_elements; ++i)
    {
      non_zero_indices[i] = i;
      non_zero_values[i] = matrix[cur % sequence_length][i];
    }
    return (++cur % sequence_length);
  }
};


class IterativeLinearSolverTest : public CppUnit::TestFixture 
{
  CPPUNIT_TEST_SUITE(IterativeLinearSolverTest);
  // ここに(テストのための)メソッドを列挙する．
  CPPUNIT_TEST(testMakeVector);
  CPPUNIT_TEST(testInstance);
  CPPUNIT_TEST(testCG);
  CPPUNIT_TEST_SUITE_END();
  static const int max_loop = 100;
  static const double eps = 0.02;
public:
  static valarray_t makeVector(const char *Y)
  {
    size_t length;
    std::istringstream is(Y);
    is >> length;
    valarray_t result(length);
    for (size_t i=0; i<length; ++i)
      is >> result[i];
    assert(is);
    return result;
  }
  void testMakeVector() 
  { 
    const valarray_t y = makeVector("3 1 2 3");
    CPPUNIT_ASSERT_DOUBLES_EQUAL(1.0, y[0], eps);
    CPPUNIT_ASSERT_DOUBLES_EQUAL(2.0, y[1], eps);
    CPPUNIT_ASSERT_DOUBLES_EQUAL(3.0, y[2], eps);
  }
  void testInstance() 
  { 
    const int dim = 3;
    StringMultiplier  prodA(dim, 0, "dummy");
    IterativeLinearSolver solver(prodA, 0, max_loop, eps);
  }
  void testCG()
  {
    const int dim = 3;
    const char *X = 
      " 8 3 4"
      " 1 5 9"
      " 6 7 2";
    const valarray_t w = makeVector(" 3 -0.03 0.466 -0.03");
    const valarray_t y = makeVector("3 1 2 3");
    StringMultiplier  prodA(dim, 3, X);
    IterativeLinearSolver solver(prodA, prodA.preconditioner(), 
				 max_loop, eps);
    int iter;
    double tol;
    valarray_t result(dim);
    // const int err = solver.solve_by_BiCGSTAB(y, result, &iter, &tol);  
    const int err = solver.solve_by_CG(prodA.xtY(y), result, &iter, &tol);  
    for (size_t i=0; i<dim; ++i)
      std::cerr << result[i] << "\n";
    CPPUNIT_ASSERT_EQUAL(0, err);
    for (size_t i=0; i<dim; ++i)
      CPPUNIT_ASSERT_DOUBLES_EQUAL(w[i], result[i], eps);
  }
};

CPPUNIT_TEST_SUITE_REGISTRATION(IterativeLinearSolverTest);

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
