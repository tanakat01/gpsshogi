// learn.cc

#include "osl/kisen.h"
#include "osl/ppair/indexList.h"
#include "osl/ppair/pairDifference.h"
#include "osl/ppair/activity.h"
#include "osl/ppair/discriminationInstance.h"
#include "osl/ppair/siblingUtil.h"
#include "osl/stat/sparseRegressionMultiplier.h"
#include "osl/stat/diagonalPreconditioner.h"
#include "osl/stat/iterativeLinearSolver.h"
#include "osl/stat/twoDimensionalStatistics.h"
#include "osl/numEffectState.h"
#include "osl/piecePairEval.h"
#include "osl/effectUtil.h"
#include "osl/moveVector.h"
#include "osl/pieceEval.h"
#include "jobBuffer.h"
#include <valarray>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-N#games] -a occurrence-filename"
       << " [-m min] [-M max] [-l] [-T threshold=20] "
       << " [-o weights filename] [-t tmp weights filename] \n"
       << endl;
  exit(1);
}


using namespace osl;
using namespace osl::ppair;

typedef JobBuffer<const DiscriminationInstanceArray*,8> buffer_t;
buffer_t buf;

/** 
 * サイズを揃えておけば buffer にあって消費していないメモリを上書きし
 * てしまうことはない．consumer が一つずつ消費するなら receive して
 * 使っている途中のものを上書きしないように，一つ余裕をみておけば良い
 */
const size_t data_pool_size = buffer_t::max_buf_size+1;
DiscriminationInstanceArray data_pool[data_pool_size];
volatile bool terminate=false;

int progressMin = 0;
int progressMax = 10000;
const char *output_filename = "weights.txt";
const char *tmp_filename = "tmp_weights.txt";
int infinite_loop = false;

typedef NumEffectState state_t;
Activity activities;

KisenFile kisenFile("../../nodist/data/kisen/01.kif");
size_t maxGames = 0;

void produce();
void consume();

int main(int argc, char **argv)
{
  nice(20);

  const char *program_name = argv[0];
  bool error_flag = false;
  extern char *optarg;
  extern int optind;
  char c;

  const char *activityFileName = 0;
  size_t threshold=20;
  while ((c = getopt(argc, argv, "a:lN:m:M:T:t:o:vh")) != EOF)
  {
    switch(c)
    {
    case 'l':   infinite_loop = true;
      break;
    case 'N':   maxGames = atoi(optarg);
      break;
    case 'm':   progressMin = atoi(optarg);
      break;
    case 'M':   progressMax = atoi(optarg);
      break;
    case 'a':   activityFileName = optarg;
      break;
    case 'T':   threshold = atoi(optarg);
      break;
    case 't':   tmp_filename = optarg;
      break;
    case 'o':   output_filename = optarg;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag || (! activityFileName))
    usage(program_name);

  activities.load(activityFileName, threshold);

  if (! maxGames)
    maxGames = kisenFile.size();

  boost::thread producer(produce), consumer(consume);
  producer.join();
  consumer.join();

  return 0;
}

/* ------------------------------------------------------------------------- */
// produce 関係
/* ------------------------------------------------------------------------- */

/**
 * 棋譜から学習用データを作り，キューにためる．
 */
void produce()
{
  size_t count = 0;
  do
  {
    for (size_t i=0;i<maxGames;i++)
    {
      if (terminate)
	break;
      
      if(i==172518) 
	continue;
      if (i % 1000 == 0)
	std::cerr << "\nprocessing " << i << "-" << i+1000 << " th record\n";
      if ((i % 100) == 0) 
	std::cerr << '.';
      NumEffectState state(kisenFile.getInitialState());
      const std::vector<Move> moves=kisenFile.getMoves(i);
      DiscriminationInstanceArray& data = data_pool[count % data_pool_size];
      SiblingUtil::generateInstances(state, moves, activities,
				     progressMin, progressMax, data);
      ++count;
      buf.send(&data);
    }
  } while ((! terminate) && infinite_loop);
  std::cerr << "produce " << count << " data\n";
  buf.send(0);
}


/* ------------------------------------------------------------------------- */
// consume 関係
/* ------------------------------------------------------------------------- */

void show_output(const char *filename, size_t length, const double *data)
{
  FILE *fp = fopen(filename, "w");
  for (size_t i=0; i<length; ++i)
  {
    fprintf(fp, "%f\n", data[i]);
  }
  fclose(fp);
}

struct PPairMultiplier : public stat::SparseRegressionMultiplier
{
  buffer_t& buf;
  mutable const DiscriminationInstanceArray *cur_array;
  mutable size_t cur_array_index;

  size_t m_skip_head;
  const double *weights;
  mutable size_t iteration;
  const char *tmp_filename;
  PPairMultiplier(buffer_t& b, size_t dimA, size_t dimX, size_t skipHead, 
		  const double *w, const char *tmp_out)
    : stat::SparseRegressionMultiplier(dimA,dimX-skipHead),
      buf(b), cur_array(0), cur_array_index(0),
      m_skip_head(skipHead), weights(w), iteration(0), tmp_filename(tmp_out)
  {
  }
  /** dotProduct between sparse vector a and dense vector b */
  static double dotProduct(const size_t a_non_zeros, 
			   const size_t *a_indices, 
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
  size_t getVector(double& y,
		   size_t *non_zero_indices, double *non_zero_values) const
  {
    while ((! cur_array)
	|| (cur_array_index >= cur_array->size()))
    {
      cur_array = buf.receive(); // may block
      cur_array_index = 0;
    }
    const DiscriminationInstance& instance = (*cur_array)[cur_array_index++];
    
    for (size_t i=0; i<instance.data.size(); ++i)
    {
      non_zero_indices[i] = instance.data[i].id;
      non_zero_values[i] = instance.data[i].val;
    }
    y = (instance.positiveExample ? 1 : -1);
    return instance.data.size();
  }
  size_t getVectorX(size_t *non_zero_indices, 
		    double *non_zero_values) const
  {
    double y;
    return getVector(y, non_zero_indices, non_zero_values);
  }
  void newIteration() const
  {
    show_output(tmp_filename, dim(), weights);
    boost::scoped_array<size_t> indices(new size_t[dim()]);
    boost::scoped_array<double> values(new double[dim()]);

    stat::TwoDimensionalStatistics stat;
    for (size_t i=0; i<m_skip_head; ++i)
    {
      double y;
      const size_t non_zeros =
	getVector(y, &indices[0], &values[0]);
      const double prediction 
	= dotProduct(non_zeros, &indices[0], &values[0], weights);
      stat.addInstance(prediction, y);
    }
    const double mse = stat.meanSquaredErrorsAdjustConstant();
    std::cerr << "At " << iteration++ << " iteration\n";
    std::cerr << "Cross Validation: " << sqrt(mse) << "\n" << std::flush;
  }
  /**
   * @param xty is b where Ax=b to solve x
   * @param diag_inv used in order to make diagonal preconditioner of X^tX
   */
  void computeXtY(double *xty, double *diag_inv)
  {
    boost::scoped_array<size_t> indices(new size_t[dim()]);
    boost::scoped_array<double> values(new double[dim()]);
	
    std::fill(&xty[0], &xty[dim()], 0.0);
    std::fill(&diag_inv[0], &diag_inv[dim()], 0.0);
    for (size_t i=0; i<m_skip_head; ++i)
    {
      getVectorX(&indices[0], &values[0]);
    }
    for (size_t i=0; i<dimX(); ++i)
    {
      double y;
      const size_t non_zeros = getVector(y, &indices[0], &values[0]);
      for (size_t ip=0; ip<non_zeros; ++ip)
      {
	const size_t p = indices[ip];
	const double vp = values[ip];
	assert(p < dim());
	xty[p] += vp*y;
	diag_inv[p] += vp*vp;
      }
    }
    for (size_t i=0; i<dim(); ++i)
    {
      diag_inv[i] = diag_inv[i] ? 1.0/diag_inv[i] : 1.0;	    
    }
  }
};

void consume()
{
  buffer_t::redundantNsleep(8000);

  const size_t dimX = maxGames*70;
  const size_t dimA = PiecePairEvalTable::maxPairIndex;
  
  const size_t skip_head = static_cast<size_t>(dimX * 0.05);
  const size_t max_loop = 100;
  const double eps = 0.001;
  std::valarray<double> result(0.0, dimA);
  int iter;
  double tol;

  PPairMultiplier prodA(buf, dimA, dimX, skip_head, &result[0],
			tmp_filename);
  std::valarray<double> b(dimA);
  std::valarray<double> diag_inv(dimA);
  std::cerr << "computing x^t y\n";
  prodA.computeXtY(&b[0], &diag_inv[0]);
  stat::DiagonalPreconditioner preconditioner(dimA);
  preconditioner.setInverseDiagonals(&diag_inv[0]);
  std::cerr << "preconditioner\n";

  stat::IterativeLinearSolver solver(prodA, &preconditioner, max_loop, eps);
    
  std::cerr << "solver started ";
  int err = 0;
#if 1
  std::cerr << "using bicgstab\n";
  err = solver.solve_by_BiCGSTAB(b, result, &iter, &tol);
#else
  std::cerr << "using cg\n";
  err = solver.solve_by_CG(b, result, &iter, &tol);
#endif
  show_output(output_filename, dimA, &result[0]);

  if (err)
    std::cerr << "solver failed " <<  err << "\n";
  terminate = true;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
