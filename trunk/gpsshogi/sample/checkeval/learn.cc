// learn.cc
/**
 * @file
 * 判別関数による展開する価値の学習.
 */
#include "nearKing24.h"
#include "osl/stat/sparseRegressionMultiplier.h"
#include "osl/stat/diagonalPreconditioner.h"
#include "osl/stat/iterativeLinearSolver.h"
#include "osl/stat/twoDimensionalStatistics.h"
#include <deque>
#include <valarray>
#include <cstdlib>
#include <cstdio>
#include <iostream>
#include <fstream>
#include <unistd.h>

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-V] [-I instances] [-P positions]"
       << " [-o weights filename] [-s] [-t tmp weights filename] \n"
       << endl;
  exit(1);
}


using namespace osl;
using namespace osl::stat;
using namespace osl::checkeval;

typedef std::valarray<double> valarray_t;

void read(const char *x_filename, const char *y_filename);
void learn(const char *output_filename, const char *tmp_filename);
void validate(const char *weights_filename);

const char *instance_filename = "instances.txt";
const char *position_filename = "positions.txt";

int main(int argc, char **argv)
{
  nice(20);

  const char *program_name = argv[0];
  bool error_flag = false;
  extern char *optarg;
  extern int optind;
  char c;

  const char *output_filename = "weights.txt";
  const char *tmp_filename = "tmp_weights.txt";
  bool validation_mode = false;

  while ((c = getopt(argc, argv, "I:P:o:t:Vvh")) != EOF)
  {
    switch(c)
    {
    case 'I':   instance_filename = optarg;
      break;
    case 'P':   position_filename = optarg;
      break;
    case 't':   tmp_filename = optarg;
      break;
    case 'o':   output_filename = optarg;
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
    validate(output_filename);
  else
    learn(output_filename, tmp_filename);

  return 0;
}

typedef CArray<signed char, NearKing24::MAX_INDEX> instance_t;

static std::deque<instance_t> instances;
typedef std::deque<double> trees_t;
static trees_t trees;

void read(const char *x_filename, const char *y_filename)
{
  std::ifstream xs(x_filename);
  std::ifstream ys(y_filename);
  
  int x_record_id, x_move_id;
  int y_record_id, y_move_id, result, tree_size, proof, disproof;
  NearKing24 n;
  assert(NearKing24::MAX_INDEX == 24*PTYPEO_SIZE + 24 + 81 + 7*2);
  while ((xs >> x_record_id >> x_move_id >> n)
	 && (ys >> y_record_id >> y_move_id >> result >> tree_size
	     >> proof >> disproof))
  {
    assert(x_record_id == y_record_id);
    assert(x_move_id == y_move_id);
    instance_t a = {0};
    for (int i=0; i<24; ++i)
    {
      const PtypeO ptypeo = n.castle[i];
      const int castle_index = (ptypeo - PTYPEO_MIN) + i*PTYPEO_SIZE;
      assert(castle_index < NearKing24::EFFECT_INDEX);
      a[castle_index] = 1;
      const int effect_index = NearKing24::EFFECT_INDEX + i;
      assert(effect_index < NearKing24::KING_INDEX);
      a[effect_index] = n.attack_effect[i];
    }
    const int x = getX(n.king_position);
    const int y = getY(n.king_position);
    a[NearKing24::KING_INDEX + (x-1)*9+y-1] = 1;
    a[NearKing24::ATTACK_STAND_INDEX + 0]  = n.attack_stand.get(PAWN);
    a[NearKing24::ATTACK_STAND_INDEX + 1]  = n.attack_stand.get(LANCE);
    a[NearKing24::ATTACK_STAND_INDEX + 2]  = n.attack_stand.get(KNIGHT);
    a[NearKing24::ATTACK_STAND_INDEX + 3]  = n.attack_stand.get(SILVER);
    a[NearKing24::ATTACK_STAND_INDEX + 4]  = n.attack_stand.get(GOLD);
    a[NearKing24::ATTACK_STAND_INDEX + 5]  = n.attack_stand.get(BISHOP);
    a[NearKing24::ATTACK_STAND_INDEX + 6]  = n.attack_stand.get(ROOK);
    a[NearKing24::DEFENSE_STAND_INDEX + 0] = n.defense_stand.get(PAWN);
    a[NearKing24::DEFENSE_STAND_INDEX + 1] = n.defense_stand.get(LANCE);
    a[NearKing24::DEFENSE_STAND_INDEX + 2] = n.defense_stand.get(KNIGHT);
    a[NearKing24::DEFENSE_STAND_INDEX + 3] = n.defense_stand.get(SILVER);
    a[NearKing24::DEFENSE_STAND_INDEX + 4] = n.defense_stand.get(GOLD);
    a[NearKing24::DEFENSE_STAND_INDEX + 5] = n.defense_stand.get(BISHOP);
    a[NearKing24::DEFENSE_STAND_INDEX + 6] = n.defense_stand.get(ROOK);

    instances.push_back(a);
    trees.push_back((result==0) 
		    ? (1.0/sqrt(sqrt(tree_size))) 
		    : (-1.0/sqrt(sqrt(tree_size))));
  }
}

double dot_product(const instance_t& a, const valarray_t& w)
{
  double sum = 0;
  for (int i=0; i<NearKing24::MAX_INDEX; ++i)
    sum += a[i]*w[i];
  return sum;
}

void validate(const char *weights_filename)
{
  valarray_t weights(NearKing24::MAX_INDEX);
  std::ifstream is(weights_filename);
  for (int i=0; i<NearKing24::MAX_INDEX; ++i)
  {
    is >> weights[i];
  }
  assert(is);
  TwoDimensionalStatistics stat;
  for (size_t i=0; i<instances.size(); ++i)
  {
    const double x = trees[i];
    const double y = dot_product(instances[i], weights);
    std::cout << x << " " << y << "\n";
    stat.addInstance(x, y);
  }
  std::cerr << stat.correlation() << "\n";
}

struct InstanceMultiplier : public SparseRegressionMultiplier
{
  mutable size_t cur;
  InstanceMultiplier() 
    : SparseRegressionMultiplier(NearKing24::MAX_INDEX), cur(0)
  {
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
    printCurrentDate();
  }
  bool getVectorX(size_t& num_elements, size_t *non_zero_indices, 
		  double *non_zero_values) const
  {
    num_elements = 0;
    for (size_t i=0; i<instances[cur].capacity(); ++i)
    {
      if (instances[cur][i])
      {
	non_zero_indices[num_elements] = i;
	non_zero_values[num_elements] = instances[cur][i];
	++num_elements;
	// TODO: instances を sparse に
      }
    }

    cur = (cur+1) % instances.size();
    return cur;
  }
};



void learn(const char *output_filename, const char *tmp_filename)
{
  std::cerr << instances.size() << "\n";
  const size_t dim = NearKing24::MAX_INDEX;
  valarray_t result(0.0, dim);
  valarray_t b(dim);
  valarray_t diag_inv(dim);

  InstanceMultiplier prodA;

  std::cerr << "computing x^t y\n";
  DoubleIteratorReader<trees_t::const_iterator> y(trees.begin());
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
  std::cerr << "tolerance achieved " << tol << "\n";
  std::ofstream os(output_filename);
  for (size_t i=0; i<dim; ++i)
    os << result[i] << "\n";
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
