#include "eval.h"
#include "analyzer.h"
#include "sparseIRLS.h"
#include "pvFile.h"
#include "quiesce.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/record/kisen.h"
#include "osl/state/numEffectState.h"
#include "osl/apply_move/applyMove.h"
#include "osl/apply_move/doUndoMoveLock.h"

#include <boost/ptr_container/ptr_vector.hpp>
#include <boost/scoped_ptr.hpp>
#include <boost/program_options.hpp>
#include <boost/thread/thread.hpp>
#include <queue>
#include <vector>
#include <valarray>
#include <string>
#include <iostream>
#include <ctime>

// TODO:
// - simple quiesce + PV
// - table piece eval
// 

namespace po = boost::program_options;
using namespace osl;
using namespace gpsshogi;
typedef std::valarray<double> valarray_t;

void analyze(size_t split, const std::string& output_prefix, 
	     size_t loop_count, const std::string& kisen_file_name);

boost::scoped_ptr<gpsshogi::Eval> eval;
std::string eval_type;
size_t num_iteration;
int main(int argc, char **argv)
{
  size_t num_records;
  size_t num_cpus;
  std::string output_prefix;
  std::string kisen_file_name;
  po::options_description options("all_options");

  options.add_options()
    ("num-records,n",
     po::value<size_t>(&num_records)->default_value(0),
     "number of records to be analyzed (all if 0)")
    ("num-cpus,N",
     po::value<size_t>(&num_cpus)->default_value(1),
     "number cpus to be used")
    ("num-iteration,m",
     po::value<size_t>(&num_iteration)->default_value(1),
     "number of toplevel iterations including search")
    ("output,o",
     po::value<std::string>(&output_prefix)->default_value("./"),
     "directory to write files (e.g., tmp/)")
    ("kisen-file,k",
     po::value<std::string>(&kisen_file_name)->default_value("../../../data/kisen/01.kif"),
     "filename for records to be analyzed")
    ("eval,e",
     po::value<std::string>(&eval_type)->default_value(std::string("piece")),
     "evaluation function (king or piece)")
    ("help", "produce help message")
    ;

  po::variables_map vm;
  try
  {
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
  if (vm.count("help")) {
    std::cerr << options << std::endl;
    return 0;
  }
  if (num_cpus == 0 || num_cpus > 8) {
    std::cerr << "do you really have so many cpus? " << num_cpus << "\n";
    return 1;
  }    

  analyze(num_cpus, output_prefix, num_records, kisen_file_name);
}

void 
writePv(PVFileWriter& pw, int record_id, int position_id, 
	Quiesce& quiesce, NumEffectState& state, Move best_move)
{
  MoveVector pv;
  pv.push_back(best_move);
  int best_value;
  {
    DoUndoMoveLock l(state, best_move);
    quiesce.quiesce(state, best_value, pv);
#ifdef DEBUG_ALL
    std::cerr << "*BEST*\n" << state << pv;
#endif
  }
  if (abs(best_value) == quiesce.infty(BLACK))
    return;

  pw.newPosition(record_id, position_id);
  pw.addPv(pv);
  
  MoveVector moves;
  LegalMoves::generate(state, moves);

  for (MoveVector::const_iterator p=moves.begin(); p!=moves.end(); ++p) {
    if (*p == best_move)
      continue;
    
    pv.clear();
    int value;
    {
      DoUndoMoveLock l(state, *p);
      pv.push_back(*p);
      quiesce.quiesce(state, value, pv, best_value-300, best_value+300);
    }
    if (abs(value) == quiesce.infty(BLACK))
      continue;

    pw.addPv(pv);
  }
  quiesce.clear();
}

void writePv(const char *pv_filename, 
	     size_t num_records, const std::string& kisen_file_name)
{
  PVFileWriter pw(pv_filename);
  KisenFile kisen_file(kisen_file_name.c_str());
  if (num_records==0)
    num_records=kisen_file.size();

  for (size_t i=0; i<num_records; i++) {
    if (i % 10 == 0) {
      if (i % 100 == 0) {
	if (i)
	  std::cerr << "\n";
	std::cerr << " * " << i << " ";
      }
      else
	std::cerr << ".";
    }

    NumEffectState state(kisen_file.getInitialState());
    const vector<Move> moves=kisen_file.getMoves(i);

    Quiesce quiesce(eval.get(), 1, 4); 
    // Quiesce quiesce(eval, 0, 5);
    for (size_t j=0; j<moves.size(); j++) {
      const Position opponent_king 
	= state.getKingPosition(alt(state.getTurn()));
      const Player turn = state.getTurn();
      // 自分の手番で相手の王が利きがある => 直前の手が非合法手
      if (state.hasEffectBy(turn, opponent_king)) {
	std::cerr << "e"; // state;
	break;
      }
      writePv(pw, i, j, quiesce, state, moves[j]);
      ApplyMoveOfTurn::doMove(state, moves[j]);
    }
  }
  std::cerr << "\n";
}

typedef vector<std::pair<int,double> > vector_t;
typedef std::list<vector_t*> list_t;
long long wait_push = 0, wait_pop = 0;
struct Queue
{
  boost::condition condition;
  boost::mutex mutex;

  typedef std::deque<list_t> queue_t;
  queue_t q;
  static const size_t max_size = 1024;
  int cur;
  list_t reading;

  Queue() : cur(0) 
  {
  }

  void push_and_clear(list_t& l)
  {
    boost::mutex::scoped_lock lk(mutex);
    while (q.size() >= max_size) {
      ++wait_push;
      condition.wait(lk);
    }
    q.push_back(list_t());
    q.back().swap(l);
    if (q.size() == 1)
      condition.notify_one();
  }
  vector_t *pop()
  {
    if (reading.empty()) {
      boost::mutex::scoped_lock lk(mutex);
      while (q.empty()) {
	++wait_pop;
	condition.wait(lk);
      }
      reading.swap(q.front());
      q.pop_front();
      if (q.size() == max_size-1)
	condition.notify_one();
    }
    vector_t *v = reading.front();
    reading.pop_front();
#if 0
    if (cur < 100)
      for (size_t i=0; i<v.size(); ++i)
	std::cerr << "pop " << v[i].first << " " << v[i].second << "\n";
#endif
    return v;
  }
};
Queue Q;

vector_t *make(double turn_coef, const MoveData& selected, const MoveData& sibling)
{
  vector_t *instance = new vector_t;
  instance->reserve(selected.diffs.size()+sibling.diffs.size()+1);
  instance->push_back(std::make_pair(-1, 1-std::max(0.0, turn_coef)));
  
  MoveData::vector_t::const_iterator p = sibling.diffs.begin();
  MoveData::vector_t::const_iterator q = selected.diffs.begin();

  while (p != sibling.diffs.end() && q != selected.diffs.end()) {
    const int index = std::min(p->first, q->first);
    double diff;		// sibling[i] - selected[i];
    if (p->first == q->first) {
      diff = p->second - q->second;
      ++p, ++q;
    }
    else if (p->first < q->first) {
      diff = p->second;		// seleceted[index] == 0
      ++p;
    }
    else {
      assert(p->first > q->first);
      diff = - (q->second);	// sibling[index] == 0
      ++q;
    }
    if (fabs(diff) > SigmoidUtil::eps) {
      instance->push_back(std::make_pair(index, diff));
    }
  }
  while (p != sibling.diffs.end()) {
    const int index = p->first;
    const double diff = p->second; // seleceted[index] == 0
    ++p;
    if (fabs(diff) > SigmoidUtil::eps) {
      instance->push_back(std::make_pair(index, diff));
    }
  }
  while (q != selected.diffs.end()) {
    const int index = q->first;
    const double diff = - (q->second); // sibling[index] == 0
    ++q;
    if (fabs(diff) > SigmoidUtil::eps) {
      instance->push_back(std::make_pair(index, diff));
    }
  }
  return instance;
}

struct ReadPVShared
{
  boost::mutex mutex;
  boost::condition condition;
  int counter;
  ReadPVShared() : counter(0) {}
};

class ReadPV
{
  const char *filename;
  const std::string& kisen_file_name;
  boost::thread *thread;
public:
  ReadPVShared *shared;
  ReadPV(const char *ifilename, const std::string& ikisen_file_name)
    : filename(ifilename), kisen_file_name(ikisen_file_name)
  {
    shared = new ReadPVShared;
    thread = new boost::thread(*this);
  }
  void operator()();
  void restart() 
  {
    boost::mutex::scoped_lock lk(shared->mutex);
    ++(shared->counter);
    shared->condition.notify_one();
  }
  void join()
  {
    {
      boost::mutex::scoped_lock lk(shared->mutex);
      --(shared->counter);
    }    
    shared->condition.notify_one();
    assert(thread);
    thread->join();
    delete thread;
    thread = 0;
  }
};

void ReadPV::operator()()
{
  while (true) {
    {
      boost::mutex::scoped_lock lk(shared->mutex);
      while (shared->counter == 0)
	shared->condition.wait(lk);
      if (shared->counter < 0)
	return;
    }

    gpsshogi::LogAnalyzer helper(eval.get(), "test-x.txt", "test-y.txt");

    int num_position = 0, num_pv = 0;
    KisenFile kisen_file(kisen_file_name.c_str());

    PVFileReader pr(filename);
    int record, position;
    MoveVector pv_best, pv;

    int cur_record=-1, cur_position=-1;
    NumEffectState state(kisen_file.getInitialState());
    vector<Move> moves;

    while (pr.newPosition(record, position)) {
      if (record != cur_record) {
	cur_record = record;
	moves = kisen_file.getMoves(cur_record);
      }
      if (position == 0) {
	cur_position = 0;
	state = NumEffectState(kisen_file.getInitialState());
      } else {
	assert(position > cur_position);
	while (position > cur_position) {
	  ApplyMoveOfTurn::doMove(state, moves[cur_position]);
	  ++cur_position;
	}
      }
    
      ++num_position;
      bool has_best_move = pr.readPv(pv);
      assert(has_best_move);
      if (!has_best_move)
	return;
      MoveData selected, sibling;
      Analyzer::analyzeLeaf(state, pv, *eval, selected);

      list_t l;
      while (pr.readPv(pv)) {
	Analyzer::analyzeLeaf(state, pv, *eval, sibling);

	const int turn_coef = (state.getTurn() == BLACK) ? 1 : -1;
	const double coef = SigmoidUtil::tpx((sibling.value - selected.value)*turn_coef);
      
	if (fabs(coef) <= SigmoidUtil::eps)		// shortcut
	  continue;
#if 1
	if (turn_coef*selected.piece_value+300 < turn_coef*sibling.piece_value)
	  continue;
#endif
	vector_t *instance = make(turn_coef, selected, sibling);
	if (instance->size() <= 1) {
	  delete instance;
	  continue;
	}
	helper.analyzePair(turn_coef, coef, selected, sibling);
	++num_pv;
	l.push_back(instance);
	if (l.size() >= 1024)
	  Q.push_and_clear(l);
      }
      if (! l.empty())
	Q.push_and_clear(l);
    }
    list_t l;
    l.push_back(new vector_t());
    Q.push_and_clear(l);
    // std::cerr << num_position << " positions " << num_pv << " pvs\n";
    boost::mutex::scoped_lock lk(shared->mutex);
    --(shared->counter);
  }
}

boost::scoped_ptr<ReadPV> read_thread;

struct QMultiplier : public osl::stat::SparseRegressionMultiplier
{
  mutable vector_t *next_i;
  mutable double next_y;
  mutable int cur;
  explicit QMultiplier(int dim) : osl::stat::SparseRegressionMultiplier(dim), next_i(0), cur(0)
  {
  }
  bool getVectorX(unsigned int& num_elements,
		  unsigned int *non_zero_indices, 
		  double *non_zero_values) const
  {
    if (next_i == 0 || next_i->empty()) {
      delete next_i;
      next_i = Q.pop();
    }
    ++cur;
    assert(! next_i->empty());
    num_elements = next_i->size() - 1;
    assert((*next_i)[0].first == -1);
    next_y = (*next_i)[0].second;
    assert(next_y == 0.0 || next_y == 1.0);
    for (size_t i=0; i<num_elements; ++i) {
      non_zero_indices[i] = (*next_i)[i+1].first;
      non_zero_values[i] = (*next_i)[i+1].second;
#if 0
      if (cur < 100)
	std::cerr << "r " << cur << " " << i << " " << non_zero_indices[i] << " " << non_zero_values[i] << "\n";
#endif
    }
    delete next_i;
    next_i = Q.pop();
    return ! next_i->empty();
  }
  void newIteration() const
  {
    assert(read_thread);
    read_thread->restart();
  }
  unsigned int computeXtY(osl::stat::DoubleReader& y, double *xty, double *diag_inv) const
  {
    assert(read_thread);
    read_thread->restart();
    return osl::stat::SparseRegressionMultiplier::computeXtY(y, xty, diag_inv);
  }
};


void learn(const valarray_t& y, valarray_t& w)
{
  QMultiplier A(eval->dimension());
  SparseIRLS solver(y, &A);
  solver.solve(w);
#if 0  
  std::cerr << "Qpop start\n";
  std::vector<unsigned int> indices(eval->dimension());
  std::vector<double> values(eval->dimension());
  unsigned int n;
  while (A.getVectorX(n, &indices[0], &values[0])) 
    ;
  std::cerr << "Qpop finish\n";
#endif
};

struct AggregateStream
{
  std::ostream& os0, &os1;
  AggregateStream(std::ostream& i0, std::ostream& i1) : os0(i0), os1(i1)
  {
  }
  template <class T> AggregateStream& operator<<(const T& t) 
  {
    os0 << t;
    os1 << t;
    return *this;
  }
};

void analyze(size_t split, const std::string& output_prefix, 
	     size_t loop_count, const std::string& kisen_file_name)
{
  if (eval_type == "piece") {
    eval.reset(new gpsshogi::PieceEval());
  }
#if 0
  else if (eval_type == "king") {
    eval.reset(new gpsshogi::KingEval());
  }
#endif
  else {
    std::cerr << "unknown eval type " << eval_type << "\n";
    throw std::runtime_error("unknown eval type");
  }

  std::string log_filename = output_prefix + "log.txt";
  std::ofstream olog(log_filename.c_str());
  AggregateStream os(std::cerr, olog);

  std::string pv_filename = output_prefix + "pv.gz";

  valarray_t w;
  for (size_t i=0; i<num_iteration; ++i) {
    os << "iteration " << i << "\n";
    time_t now = time(0);
    os << " start search " << ctime(&now);
    writePv(pv_filename.c_str(), loop_count, kisen_file_name);

  
    now = time(0);
    os << " gather y " << ctime(&now);
    read_thread.reset(new ReadPV(pv_filename.c_str(), kisen_file_name));
    valarray_t y;
    {
      read_thread->restart();
      std::vector<double> vy;
      while (true) {
	vector_t *instance = Q.pop();
	if (instance->empty()) {
	  delete instance;
	  break;
	}
	vy.push_back((*instance)[0].second);
	delete instance;
      }
      y.resize(vy.size());
      std::copy(vy.begin(), vy.end(), &y[0]);
    }
    os << " y " << y.size() << "\n";

    now = time(0);
    os << " start irls " << ctime(&now);
    learn(y, w);

    eval->setWeight(&w[0]);
    eval->showSummary(std::cerr);
    eval->showSummary(olog);
    {
      std::ostringstream ss;
      ss << output_prefix << "irls-" << i << ".txt";
      eval->save(ss.str().c_str());
    }
  }
  
  time_t now = time(0);
  os << ctime(&now);
  read_thread->join();
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
