// learn.cc

#include "osl/kisen.h"
#include "osl/ppair/indexList.h"
#include "osl/ppair/pairDifference.h"
#include "osl/ppair/activity.h"
#include "osl/ppair/discriminationInstance.h"
#include "osl/ppair/siblingUtil.h"
#include "osl/numEffectState.h"
#include "osl/piecePairEval.h"
#include "osl/effectUtil.h"
#include "osl/moveVector.h"
#include "osl/pieceEval.h"
#include "osl/progress.h"
#include <boost/shared_ptr.hpp>
#include <boost/thread/thread.hpp>
#include <boost/thread/xtime.hpp>
#include <boost/thread/mutex.hpp>
#include <boost/thread/condition.hpp>
#include <deque>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-N#games] -a occurrence-filename"
       << " [-m min] [-M max] [-l] [-T threshold=20] \n"
       << endl;
  exit(1);
}


using namespace osl;
using namespace osl::ppair;

/**
 * thread safe な学習用データのキュー
 */
struct InstanceQueue
{
public:
  typedef boost::shared_ptr<DiscriminationInstance> data_t;
  typedef std::deque<data_t> que_t;
private:
  que_t q;
  boost::mutex monitor;
  boost::condition buffer_not_full, buffer_not_empty;
  static const size_t max_q_size = 128*1024;
  size_t count;
public:
  InstanceQueue() : count(0)
  {
  }
  ~InstanceQueue()
  {
    std::cerr << "q count " << count << "\n";
  }
  void push(data_t e)
  {
    {
      boost::mutex::scoped_lock lk(monitor);
      while (q.size() > max_q_size)
	buffer_not_full.wait(lk);
      q.push_back(e);
    }
    buffer_not_empty.notify_one();
  }
  /** 番兵用 */
  void push()
  {
    push(data_t());
  }
  data_t pop()
  {
    data_t result;
    {
      boost::mutex::scoped_lock lk(monitor);
      while (q.empty())
	buffer_not_empty.wait(lk);
      result = q.front();
      q.pop_front();
      ++count;
    }
    buffer_not_full.notify_one();
    return result;
  }
};

InstanceQueue queue;

int progressMin = 0;
int progressMax = 10000;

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
  while ((c = getopt(argc, argv, "N:m:M:t:a:lvh")) != EOF)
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

size_t processRecord(state_t& state, const std::vector<Move>& moves);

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
      if(i==172518) 
	continue;
      if (i % 1000 == 0)
	std::cerr << "\nprocessing " << i << "-" << i+1000 << " th record\n";
      if ((i % 100) == 0) 
	std::cerr << '.';
      NumEffectState nState(kisenFile.getInitialState());
      state_t eState(nState);
      const std::vector<Move> moves=kisenFile.getMoves(i);
      count += processRecord(eState, moves);
    }
  } while (infinite_loop);
  std::cerr << "produce " << count << " data\n";
  queue.push();
}

size_t processState(const state_t& state, int progress, Move nextMove)
{
  MoveVector siblings;
  SiblingUtil::generateSiblings(state, siblings);

  boost::shared_ptr<DiscriminationInstance> 
    example(new DiscriminationInstance());
  PairDifference::computeDifference(state, progress, nextMove, true, 
				    activities, *example);
  queue.push(example);
  for (size_t k=0; k<siblings.size(); ++k)
  {
    const Move m = siblings[k];
    if (m == nextMove)
      continue;
    example.reset(new DiscriminationInstance());
    PairDifference::computeDifference(state, progress, m, false, 
				      activities, *example);
    queue.push(example);
  }
  return siblings.size();
}
size_t processRecord(state_t& state, const std::vector<Move>& moves)
{
  Progress progress(state);
  size_t count = 0;
  for(size_t j=0;j<moves.size();j++)
  {
    const Player turn = state.getTurn();

    // 自分の手番で相手の王が利きがある => 直前の手が非合法手
    if (EffectUtil::isKingInCheck(alt(turn), state)
	|| (! state.isValidMove(moves[j]))) 
    {
      std::cerr << "e"; // eState;
      break;
    }

    if (progress.getVal() < progressMin)
      goto next;
    if (progress.getVal() >= progressMax)
      break;
    count += processState(state, progress.getVal(), moves[j]);
  next:
    ApplyMoveOfTurn::doMove(progress, state, moves[j]);
    state.doMove(moves[j]);
  }
  return count;
}

/* ------------------------------------------------------------------------- */
// consume 関係
/* ------------------------------------------------------------------------- */

#if 0
struct PPairMultiplier : public Training::SparseRegressionMultiplier
{
    size_t m_skip_head;
    const double *weights;
    mutable size_t iteration;
    TextInputMultiplier(size_t dimA, size_t dimX, 
			size_t skipHead,
			const double *w)
	: Training::SparseRegressionMultiplier(dimA,dimX-skipHead),
	  m_skip_head(skipHead), weights(w), iteration(0)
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
    void newIteration() const
    {
	write_values(tmp_filename, dim(), weights);
	boost::scoped_array<size_t> indices(new size_t[dim()]);
	boost::scoped_array<double> values(new double[dim()]);

	Training::TwoDimensionalStatistics stat;
	for (size_t i=0; i<m_skip_head; ++i)
	{
	    double y;
	    const size_t non_zeros =
		Training::TextInstanceParser::parse(dim(), y, &indices[0], &values[0]);
	    const double prediction 
		= dotProduct(non_zeros, &indices[0], &values[0], weights);
	    stat.addInstance(prediction, y);
	}
	const double mse = stat.meanSquaredErrorsAdjustConstant();
	std::cerr << "At " << iteration++ << " iteration\n";
	std::cerr << "Cross Validation: " << sqrt(mse) << "\n" << std::flush;
    }
    size_t getVectorX(size_t *non_zero_indices, 
		      double *non_zero_values) const
    {
	double y;		// ignore
	return Training::TextInstanceParser::parse(dim(), y, non_zero_indices, non_zero_values);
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
	    double y;
	    Training::TextInstanceParser::parse(dim(), y, &indices[0], &values[0]);
	}
	for (size_t i=0; i<dimX(); ++i)
	{
	    double y;
	    const size_t non_zeros = 
		Training::TextInstanceParser::parse(dim(), y, &indices[0], &values[0]);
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
#endif
void consume()
{
  InstanceQueue::data_t result;
  do
  {
    result = queue.pop();
  } while (result);
#if 0
  const size_t dimX = 1000;
  const size_t dimA = PiecePairEvalTable::maxPairIndex;
  
  std::valarray<double> result(dimA);
  int iter;
  double tol;

  PPairMultiplier prodA(dimA, dimX, skip_head, &result[0]);
  std::cerr << "prodA\n";
    
  std::valarray<double> b(dimA);
  std::cerr << "b\n";
  std::valarray<double> diag_inv(dimA);
  std::cerr << "diag_inv\n";
  prodA.computeXtY(&b[0], &diag_inv[0]);
  Training::DiagonalPreconditioner preconditioner(dimA);
  preconditioner.setInverseDiagonals(&diag_inv[0]);
  std::cerr << "preconditioner\n";

  Training::IterativeLinearSolver solver(prodA, &preconditioner, max_loop, eps);
    
  std::cerr << "solver started ";
  int err = 0;
  // std::cerr << "using bicgstab\n";
  // err = solver.solve_by_BiCGSTAB(b, result, &iter, &tol);
  std::cerr << "using cg\n";
  err = solver.solve_by_CG(b, result, &iter, &tol);
  show_output(output_filename, dimA, &result[0]);

  if (err)
    std::cerr << "solver failed " <<  err << "\n";
#endif
}

/* ------------------------------------------------------------------------- */

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
