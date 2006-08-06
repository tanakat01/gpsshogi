/* linear_solver.cc
 */
#include "gpsshogi/stat/weightRecorder.h"
#include "osl/stat/iterativeLinearSolver.h"
#include "osl/stat/sparseRegressionMultiplier.h"
#include "osl/stat/twoDimensionalStatistics.h"
#include "osl/stat/diagonalPreconditioner.h"
#include <boost/program_options.hpp>
#include <valarray>
#include <sstream>
#include <stdexcept>
#include <iostream>

namespace po = boost::program_options;

// compute w s.t. x'x w = x'y  (least squares)
// x and y are given from stdin.
// program reads instances repeatedly, and
// an instance is a line of y_i x_i.
// x_i consists of (index value) pairs of its non-zero elements.

// e.g.
// x         w     y
// 8 3 4     1     26
// 1 5 9  *  2  =  38
// 6 7 2     3     26
// 0 1 1            5

// % ./linear_solver -f 3 -e 4
// repeatedly type the following lines
// 26  0 8  1 3  2 4
// 38  0 1  1 5  2 9
// 26  0 6  1 7  2 2
//  5  1 1  2 1
// % cat w.txt
// 1 2 3

void solve(size_t num_features, size_t num_instances, size_t skip_head,
	   const char *output_filename, const char *tmp_filename);

int main(int argc, char *argv[])
{
  size_t num_features = 0;
  size_t num_elements = 0;
  size_t skip_head = 0;
  std::string output_filename;
  std::string tmp_filename;

  po::options_description options;
  options.add_options()
    ("num-features,f", po::value<size_t>(&num_features)->default_value(0),
     "number of features")
    ("num-elements,e", po::value<size_t>(&num_elements)->default_value(0),
     "number of elements")
    ("skip-head,s", po::value<size_t>(&skip_head)->default_value(0),
     "number of elements separated for cross validation")
    ("output-filename,o", 
     po::value<std::string>(&output_filename)->default_value("w.txt"),
     "filename for weights")
    ("tmp-filename,t", 
     po::value<std::string>(&tmp_filename)->default_value("tmp-w.txt"),
     "filename for interim weights")
    ;
  po::variables_map vm;
  try {
    po::store(po::parse_command_line(argc, argv, options), vm);
    po::notify(vm);
  }
  catch (std::exception& e)
  {
    std::cerr << "error in parsing options" << std::endl
	      << e.what() << std::endl;
    std::cerr << options << std::endl;
    return 1;
  }
  if (vm.count("help") || num_features == 0 || num_elements == 0) {
    std::cerr << options << std::endl;
    return 0;
  }

  solve(num_features, num_elements, skip_head,
	output_filename.c_str(), tmp_filename.c_str());
}

using gpsshogi::stat::WeightRecorder;
class StreamMultiplier : public osl::stat::SparseRegressionMultiplier
{
  size_t m_num_instances;
  size_t m_skip_head;
  mutable size_t iteration;
  const double *weights;
  WeightRecorder recorder;
  mutable double next_y;		// state dependent
  mutable size_t cur_instance;	// state dependent
public:
  StreamMultiplier(size_t num_features, size_t num_instances,
		   size_t skip_head,
		   const double *w, const char *tmp_out)
    : SparseRegressionMultiplier(num_features),
      m_num_instances(num_instances), m_skip_head(skip_head),
      iteration(0), weights(w), recorder(tmp_out), next_y(0.0),
      cur_instance(0)
  {
    assert(m_skip_head*2 <= m_num_instances);
    assert(num_features <= m_num_instances);
  }
  ~StreamMultiplier();

  bool getVectorX(unsigned int& num_elements,
		  unsigned int *non_zero_indices, 
		  double *non_zero_values) const;
  void newIteration() const;
  void computeXtY(double *xty, double *diag_inv);

  static double dotProduct(const unsigned int a_non_zeros, 
			   const unsigned int *a_indices, 
			   const double *a_values,
			   const double *b)
  {
    double result = 0.0;
    for (size_t i=0; i<a_non_zeros; ++i)
    {
      result += a_values[i]*b[a_indices[i]];
    }
    return result;
  }
};

StreamMultiplier::~StreamMultiplier()
{
}

void StreamMultiplier::computeXtY(double *xty, double *diag_inv)
{
  // SparseRegressionMultiplier::computeXtY で y.read() が getVectorX 
  // の後に呼ばれることに依存
  assert(cur_instance == 0);
  if (m_skip_head) {
    boost::scoped_array<unsigned int> indices_dummy(new unsigned int[dim()]);
    boost::scoped_array<double> values_dummy(new double[dim()]);
    unsigned int num_elements_dummy;
    while (cur_instance < m_skip_head) {
#ifndef NDEBUG
      const bool go_next = 
#endif
	getVectorX(num_elements_dummy, &indices_dummy[0], &values_dummy[0]);
      assert(go_next);
    }
  }
    
  osl::stat::DoubleReferenceReader y(next_y);
  SparseRegressionMultiplier::computeXtY(y, xty, diag_inv);
}

bool StreamMultiplier::getVectorX(unsigned int& num_elements,
				  unsigned int *non_zero_indices, 
				  double *non_zero_values) const
{
  // file からbinary で読む方法もほしい。
  num_elements = 0;
  std::string line;
  if (! std::getline(std::cin, line))
    throw std::runtime_error("read_error");
  std::istringstream is(line);
  is >> next_y;
  
  int index;
  int value;
  while (is >> index >> value) {
    non_zero_indices[num_elements] = index;
    non_zero_values[num_elements] = value;
    ++num_elements;
  }
  ++cur_instance;
  if (cur_instance >= m_num_instances)
    cur_instance = 0;
  return cur_instance;
}

void StreamMultiplier::newIteration() const
{
  assert(cur_instance == 0);
  recorder.write(iteration++, dim(), weights);

  if (m_skip_head == 0)
    return;

  osl::stat::TwoDimensionalStatistics stat;
  boost::scoped_array<unsigned int> indices(new unsigned int[dim()]);
  boost::scoped_array<double> values(new double[dim()]);

  while (cur_instance < m_skip_head)
  {
    unsigned int non_zeros;
#ifndef NDEBUG
    const bool go_next = 
#endif
      getVectorX(non_zeros, &indices[0], &values[0]);
    assert(go_next);
    const double prediction 
      = dotProduct(non_zeros, &indices[0], &values[0], weights);
    std::cerr << "validation " << prediction << " " << next_y << "\n";
    stat.addInstance(prediction, next_y);
  }

  const double mse = stat.meanSquaredErrorsAdjustConstant();
  std::cerr << "At " << iteration << " iteration\n";
  std::cerr << "Cross Validation: " << sqrt(mse) << "\n" << std::flush;
}

void solve(size_t num_features, size_t num_instances, size_t skip_head,
	   const char *output_filename, const char *tmp_filename)
{
  const size_t max_loop = 10;
  const double eps = 0.001;
  std::valarray<double> result(0.0, num_features);
  int iter;
  double tol;

  StreamMultiplier prod_A(num_features, num_instances, skip_head,
			  &result[0], tmp_filename);
  std::valarray<double> b(num_features);
  std::valarray<double> diag_inv(num_features);
  std::cerr << "computing x^t y\n";
  prod_A.computeXtY(&b[0], &diag_inv[0]);
  osl::stat::DiagonalPreconditioner preconditioner(num_features);
  preconditioner.setInverseDiagonals(&diag_inv[0]);
  std::cerr << "preconditioner\n";

  osl::stat::IterativeLinearSolver solver(prod_A, &preconditioner, max_loop, eps);
  std::cerr << "solver started ";
  int err = 0;

  std::cerr << "using cg\n";
  err = solver.solve_by_CG(b, result, &iter, &tol);

  WeightRecorder::write(output_filename, num_features, &result[0]);  
  if (err)
    std::cerr << "solver failed " <<  err << "\n";
  else if (skip_head)
    prod_A.newIteration();
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
