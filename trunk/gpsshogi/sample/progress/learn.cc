// learn.cc
// 判別関数の学習
#include "osl/stat/sparseRegressionMultiplier.h"
#include "osl/stat/diagonalPreconditioner.h"
#include "osl/stat/iterativeLinearSolver.h"
#include "osl/stat/twoDimensionalStatistics.h"
#include "osl/record/kisen.h"
#include "osl/numEffectState.h"
#include "osl/effectUtil.h"
#include <deque>
#include <valarray>
#include <cstdlib>
#include <cstdio>
#include <iostream>
#include <unistd.h>

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-N#games]"
       << " [-o weights filename] [-t tmp weights filename] \n"
       << endl;
  exit(1);
}


using namespace osl;
using namespace osl::stat;

typedef NumEffectState state_t;
typedef std::valarray<double> valarray_t;

void processRecord(osl::vector<Move> const& moves);
void learn(const char *output_filename, const char *tmp_filename);

int main(int argc, char **argv)
{
  nice(20);

  const char *program_name = argv[0];
  bool error_flag = false;
  extern char *optarg;
  extern int optind;
  char c;

  size_t maxGames = 0;
  const char *output_filename = "weights.txt";
  const char *tmp_filename = "tmp_weights.txt";
  // int infinite_loop = true;

  while ((c = getopt(argc, argv, "N:o:t:vh")) != EOF)
  {
    switch(c)
    {
    case 'N':   maxGames = atoi(optarg);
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
  if (error_flag)
    usage(program_name);

  KisenFile kisenFile("../../data/kisen/01.kif");

  if (! maxGames)
    maxGames = kisenFile.size();
  for (size_t i=0; i<maxGames; ++i)
  {
    const vector<Move> moves=kisenFile.getMoves(i);
    processRecord(moves);
  }
  learn(output_filename, tmp_filename);
  return 0;
}

// 棋譜からXの1行を作る
struct Instance
{
  enum { MAX_ELEMENTS = 4 };
  size_t indices[MAX_ELEMENTS];
  bool values[MAX_ELEMENTS];		// true: +1, false: -1
  unsigned char size;
  Instance() : size(0)
  {
  }
  void add(size_t index, bool added)
  {
    assert(size < MAX_ELEMENTS);
    indices[size] = index;
    values[size] = added;
    ++size;
  }
  void clear() { size = 0; }
};

std::ostream& operator<<(std::ostream& os, const Instance& e)
{
  for (size_t i=0; i<e.size; ++i)
    os << e.indices[i] << " " << e.values[i] << "  ";
  return os;
}

static std::deque<Instance> instances;

/**
 * ptypeo * position に重みがあると考えた場合の進行度
 */
struct PtypeOPosition
{
  static size_t maxIndex()
  {
    return PTYPEO_SIZE * POSITION_SIZE;
  }
  static size_t index(PtypeO ptypeo, Position pos)
  {
    const size_t result = pos*PTYPEO_SIZE + ptypeo - PTYPEO_MIN;
    assert(result < maxIndex());
    return result;
  }
  static void diff(Move m, Instance& e)
  {
    e.add(index(getOldPtypeO(m), getFrom(m)), false);
    e.add(index(getPtypeO(m), getTo(m)), true);
    if (const Ptype captured = getCapturePtype(m))
    {
      const Player opponent = alt(getPlayer(m));
      const PtypeO capturedo = newPtypeO(opponent, captured);
      e.add(index(capturedo, getTo(m)), false);
      e.add(index(::osl::captured(capturedo), OFFBOARD), true);
    }
  }
};

void processRecord(osl::vector<Move> const& moves)
{
  NumEffectState state((SimpleState(HIRATE)));
  for (size_t i=0; i<moves.size (); ++i)
  {
    if (EffectUtil::isKingInCheck(alt(state.getTurn()), state))
    {
      // 自分の手番で相手の王が利きがある => 直前の手が非合法手
      std::cerr << "e"; // state;
      break;
    }

    Instance e;
    PtypeOPosition::diff(moves[i], e);
    // std::cerr << e << "\n";
    instances.push_back(e);

    state.doMove(moves[i]);
  }
}

struct InstanceMultiplier : public SparseRegressionMultiplier
{
  mutable size_t cur;
  InstanceMultiplier() 
    : SparseRegressionMultiplier(PtypeOPosition::maxIndex()), cur(0)
  {
  }
  bool getVectorX(size_t& num_elements, size_t *non_zero_indices, 
		  double *non_zero_values) const
  {
    num_elements = instances[cur].size;
    for (size_t i=0; i<num_elements; ++i)
    {
      non_zero_indices[i] = instances[cur].indices[i];
      assert(non_zero_indices[i] < dim());
      non_zero_values[i]  = (instances[cur].values[i] ? 1.0 : -1.0);
    }
    cur = (cur+1) % instances.size();
    return cur;
  }
};


void learn(const char *output_filename, const char *tmp_filename)
{
  std::cerr << instances.size() << "\n";
  const size_t dim = PtypeOPosition::maxIndex();
  valarray_t result(0.0, dim);
  valarray_t b(dim);
  valarray_t diag_inv(dim);

  InstanceMultiplier prodA;

  std::cerr << "computing x^t y\n";
  DoubleConstReader y(1.0);
  prodA.computeXtY(y, &b[0], &diag_inv[0]);
  DiagonalPreconditioner preconditioner(dim);
  preconditioner.setInverseDiagonals(&diag_inv[0]);
  std::cerr << "preconditioner\n";

  IterativeLinearSolver solver(prodA, &preconditioner, 20, 0.01);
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
  
  std::ofstream os(output_filename);
  for (size_t i=0; i<dim; ++i)
    os << result[i] << "\n";
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
