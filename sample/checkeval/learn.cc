// learn.cc
/**
 * @file
 * 判別関数による展開する価値の学習.
 */
#include "osl/checkmate/h_estimator/nearKing24.h"
#include "osl/stat/sparseRegressionMultiplier.h"
#include "osl/stat/diagonalPreconditioner.h"
#include "osl/stat/iterativeLinearSolver.h"
#include "osl/stat/twoDimensionalStatistics.h"
#include "osl/stat/average.h"
#include <deque>
#include <valarray>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <iostream>
#include <fstream>
#include <unistd.h>

using namespace osl;
using namespace osl::stat;
using namespace osl::checkmate::h_estimator;

#define USE_SECOND_ORDER

#ifdef USE_SECOND_ORDER
static const int DIMENSION = (NearKing24::MAX_INDEX*NearKing24::MAX_INDEX);
#else
static const int DIMENSION = NearKing24::MAX_INDEX;
#endif

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-VC] [-E eps] [-I instances] [-P positions] [-T threshold]"
       << " [-w weights filename] [-s size] [-S saturation] [-M [pd]] \n"
       << " -V validate\n"
       << " -C count\n"
       << endl;
  exit(1);
}


typedef std::valarray<double> valarray_t;

void read(const char *x_filename, const char *y_filename);
void learn(const char *output_filename);
double validate(const char *weights_filename);
void count(const char *count_filename, unsigned int begin=0);

const char *instance_filename = "instances-l.txt";
const char *position_filename = "positions-l.txt";
const char *count_filename = "count.txt";

double eps = 0.00001;
int threshold = 250;
const unsigned int reserve_for_validation = 1024;

enum TargetMode { PROOF, DISPROOF };
TargetMode mode = PROOF;
unsigned int max_instances = static_cast<unsigned int>(-1);
int saturation = 1024;

int main(int argc, char **argv)
{
  nice(20);

  const char *program_name = argv[0];
  bool error_flag = false;
  extern char *optarg;
  extern int optind;
  char c;

  const char *weights_filename = "weights.txt";
  bool count_mode = false;
  bool validation_mode = false;

  while ((c = getopt(argc, argv, "CE:I:M:P:w:s:S:T:Vvh")) != EOF)
  {
    switch(c)
    {
    case 'C':   count_mode = true;
      break;
    case 'E':	eps = atof(optarg);
      break;
    case 'I':   instance_filename = optarg;
      break;
    case 'M':	
      switch (optarg[0])
      {
      case 'p': mode = PROOF;
	break;
      case 'd': mode = DISPROOF;
	break;
      default:
	assert(0);
      }
      break;
    case 'P':   position_filename = optarg;
      break;
    case 's':	max_instances = atoi(optarg);
      break;
    case 'S':	saturation = atoi(optarg);
      break;
    case 'T':	threshold = atoi(optarg);
      break;
    case 'w':   weights_filename = optarg;
      break;
    case 'V':   validation_mode = true;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag)
    usage(program_name);
  read(instance_filename, position_filename);
  if (validation_mode)
    validate(weights_filename);
  else if (count_mode)
    count(count_filename);
  else
    learn(weights_filename);

  return 0;
}

typedef NearKing24::instance_t instance_t;
typedef NearKing24::instance2_t instance2_t;

#ifdef USE_SECOND_ORDER
static std::deque<instance2_t> instances;
#else
static std::deque<instance_t> instances;
#endif
typedef std::deque<double> target_t;
static target_t target;

void read(const char *x_filename, const char *y_filename)
{
  std::ifstream xs(x_filename);
  std::ifstream ys(y_filename);
  
  int x_record_id, x_move_id;
  int y_record_id, y_move_id, proof, disproof;
  NearKing24 n;
  assert(NearKing24::MAX_INDEX == 24*PTYPEO_SIZE + 24 + 81 + 7*2 +1);
  while ((xs >> x_record_id >> x_move_id >> n)
	 && (ys >> y_record_id >> y_move_id >> proof >> disproof)
	 && (instances.size() < max_instances))
  {
    assert(x_record_id == y_record_id);
    assert(x_move_id == y_move_id);
    proof = std::min(proof, saturation);
    disproof = std::min(disproof, saturation);

    const instance_t a = n.make_instance();
#ifdef USE_SECOND_ORDER
    const instance2_t a2 = NearKing24::make_instance2(a);
    instances.push_back(a2);
#else
    instances.push_back(a);
#endif
    target.push_back((mode == PROOF) ? proof : disproof);
  }
  // assert(reserve_for_validation*10 < instances.size());
}

double validate(valarray_t& weights, size_t num_instances, bool verbose)
{
  TwoDimensionalStatistics stat;
  Average intercept;
  num_instances = std::min(instances.size(), num_instances);
  for (size_t i=0; i<num_instances; ++i)
  {
    const double x = NearKing24::dot_product(instances[i], &weights[0]);
    const double y = target[i];
    if (verbose)
      std::cout << x << " " << y << "\n";
    intercept.add(y - x);
    stat.addInstance(x, y);
  }
  const double correlation = stat.correlation();
  std::cerr << correlation << "\n";
  std::cerr << intercept.getAverage() << "\n";
  return correlation;
}

double validate(const char *weights_filename)
{
  valarray_t weights(DIMENSION);
  std::ifstream is(weights_filename);
  for (int i=0; i<DIMENSION; ++i)
  {
    is >> weights[i];
  }
  assert(is);
  return validate(weights, instances.size(), true);
}


std::valarray<int> counts(0, DIMENSION);
void count(const char *count_filename, unsigned int begin)
{
  counts = 0;
  for (size_t i=begin; i<instances.size(); ++i)
  {
#ifdef USE_SECOND_ORDER
    const instance2_t& a2 = instances[i];
    for (unsigned int j=0; j<a2.size(); ++j)
    {
      ++counts[a2[j].first];
    }
#else
    for (int j=begin; j<DIMENSION; ++j)
    {
      if (instances[i][j])
	++counts[j];
    }
#endif
  }

  std::ofstream os(count_filename);
  for (int j=0; j<DIMENSION; ++j)
  {
    os << counts[j] << "\n";
  }
}

struct InstanceMultiplier : public SparseRegressionMultiplier
{
  mutable unsigned int cur;
  const int threshold;
  valarray_t& weights;
  mutable double best_correlation;
  mutable unsigned int cur_iteration;
  mutable unsigned int best_iteration;
  const char *filename;
  explicit InstanceMultiplier(valarray_t& w, int t, const char *f) 
    : SparseRegressionMultiplier(DIMENSION), cur(0), 
      threshold(t), weights(w), best_correlation(0.0),
      cur_iteration(0), best_iteration(0), filename(f)
  {
  }
  ~InstanceMultiplier()
  {
    newIteration();
  }
  void printCurrentDate() const
  {
   struct tm *cur;
   time_t ct;
   time(&ct);
   cur=localtime(&ct);
   std::cerr << cur->tm_hour << ":" << cur->tm_min << ":" << cur->tm_sec
	     << "\n";
  }
  void newIteration() const
  {
    ++cur_iteration;
    printCurrentDate();
    const double correlation 
      = validate(weights, reserve_for_validation, false);
    if (/*(! isnan(correlation)) &&*/ (best_correlation < correlation))
    {
      best_correlation = correlation;
      best_iteration = cur_iteration;
      std::ofstream os(filename);
      for (int i=0; i<DIMENSION; ++i)
      {
	os << weights[i] << "\n";
      }
    }
    std::cerr << "best " << best_iteration << " " << best_correlation << "\n";
  }
  bool getVectorX(size_t& num_elements, size_t *non_zero_indices, 
		  double *non_zero_values) const
  {
    num_elements = 0;
#ifdef USE_SECOND_ORDER
    const instance2_t& a2 = instances[cur];
    for (size_t i=0; i<a2.size(); ++i)
    {
      if (counts[a2[i].first] > threshold)
      {
	non_zero_indices[num_elements] = a2[i].first;
	non_zero_values[num_elements] = a2[i].second;
	++num_elements;
      }
    }
#else
    for (size_t i=0; i<instances[cur].capacity(); ++i)
    {
      if (instances[cur][i] && (counts[i] > threshold))
      {
	non_zero_indices[num_elements] = i;
	non_zero_values[num_elements] = instances[cur][i];
	++num_elements;
	// TODO: instances を sparse に
      }
    }
#endif
    ++cur;
    if (cur >= instances.size())
    {
      cur = reserve_for_validation;
      return false;
    }
    return true;
  }
};



void learn(const char *weights_filename)
{
  std::cerr << instances.size() << "\n";
  count(count_filename, reserve_for_validation);

  const size_t dim = DIMENSION;
  valarray_t result(0.0, dim);
  {
    std::ifstream is(weights_filename);
    for (int i=0; i<DIMENSION; ++i)
    {
      is >> result[i];
      if (counts[i] <= threshold)
	result[i] = 0.0;
    }
    if (! is)
      std::cerr << "warning: initial weights read failure\n";
  }
  valarray_t b(dim);
  valarray_t diag_inv(dim);

  InstanceMultiplier prodA(result, threshold, weights_filename);

  std::cerr << "computing x^t y\n";
  DoubleIteratorReader<target_t::const_iterator> y(target.begin());
  prodA.computeXtY(y, &b[0], &diag_inv[0]);
  DiagonalPreconditioner preconditioner(dim);
  preconditioner.setInverseDiagonals(&diag_inv[0]);
  std::cerr << "preconditioner\n";

  IterativeLinearSolver solver(prodA, &preconditioner, 40, eps);
  std::cerr << "solver started ";
  int err = 0;
  int iter;
  double tol;
#if 0
  std::cerr << "using bicgstab\n";
  err = solver.solve_by_BiCGSTAB(b, result, &iter, &tol);
#else
  std::cerr << "using cg\n";
  err = solver.solve_by_CG(b, result, &iter, &tol);
#endif
  std::cerr << "tolerance achieved " << tol << "\n";
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
