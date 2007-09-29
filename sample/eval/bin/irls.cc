#include "eval/eval.h"
#include "analyzer.h"
#include "sparseIRLS.h"
#include "pvFile.h"
#include "quiesce.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/record/kisen.h"
#include "osl/state/numEffectState.h"
#include "osl/apply_move/applyMove.h"
#include "osl/apply_move/doUndoMoveLock.h"
#include "osl/misc/realTime.h"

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
#include <unistd.h>

// TODO:
// - simple quiesce + PV
// - table piece eval
// 

namespace po = boost::program_options;
using namespace osl;
using namespace gpsshogi;
typedef std::valarray<double> valarray_t;

void analyze(size_t split, const std::string& output_prefix, 
	     size_t start_id, size_t num_records, const std::string& kisen_filename);

boost::scoped_ptr<gpsshogi::Eval> eval;
std::string eval_type;
size_t num_iteration;
double lambda;
int main(int argc, char **argv)
{
  nice(20);
  
  size_t kisen_start, num_records;
  size_t num_cpus;
  std::string output_prefix;
  std::string kisen_filename;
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
    ("kisen-start",
     po::value<size_t>(&kisen_start)->default_value(0),
     "start id of kisen records")
    ("kisen-file,k",
     po::value<std::string>(&kisen_filename)->default_value("../../../data/kisen/01.kif"),
     "filename for records to be analyzed")
    ("eval,e",
     po::value<std::string>(&eval_type)->default_value(std::string("piece")),
     "evaluation function (king or piece)")
    ("lambda",
     po::value<double>(&lambda)->default_value(0),
     "lambda for l2 regularization")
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

  analyze(num_cpus, output_prefix, kisen_start, num_records, kisen_filename);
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
    if (! quiesce.quiesce(state, best_value, pv))
      return;
#ifdef DEBUG_ALL
    std::cerr << "*BEST*\n" << state << pv;
#endif
  }
  if (abs(best_value) == quiesce.infty(BLACK))
    return;

#ifdef DEBUG_PV
  {
    DoUndoMoveStack<NumEffectState> stack;
    Analyzer::makeLeaf(stack, state, pv);
    if (state.hasEffectBy(BLACK, state.getKingPosition<WHITE>())
	|| state.hasEffectBy(WHITE, state.getKingPosition<BLACK>()))
      // return; // 
      std::cerr << state;

    assert(! state.hasEffectBy(BLACK, state.getKingPosition<WHITE>()));
    assert(! state.hasEffectBy(WHITE, state.getKingPosition<BLACK>()));
  }
#endif
  pw.newPosition(record_id, position_id);
  pw.addPv(pv);
#if 0
  std::cerr << "go quiesce " << record_id << " " << position_id
	    << "\n";
#endif
  MoveVector moves;
  LegalMoves::generate(state, moves);
  size_t move_id = 0;
  for (MoveVector::const_iterator p=moves.begin(); p!=moves.end(); ++p, ++move_id) {
    if (*p == best_move)
      continue;
#if 0
    if (record_id == 51 && position_id == 119)
      std::cerr << "go quiesce " << record_id << " "
		<< position_id << " " << move_id << "\n";
#endif
    pv.clear();
    int value;
    {
      DoUndoMoveLock l(state, *p);
      pv.push_back(*p);
      if (! quiesce.quiesce(state, value, pv, best_value-300, best_value+300))
	continue;
    }
    if (abs(value) == quiesce.infty(BLACK))
      continue;
#ifdef DEBUG_PV
    {
      DoUndoMoveStack<NumEffectState> stack;
      Analyzer::makeLeaf(stack, state, pv);
      if (state.hasEffectBy(BLACK, state.getKingPosition<WHITE>())
	  || state.hasEffectBy(WHITE, state.getKingPosition<BLACK>())) {
	// continue;
	std::cerr << state << pv << value << "\n" << record_id << " "
		  << position_id << " " << move_id << "\n";
      }

      assert(! state.hasEffectBy(BLACK, state.getKingPosition<WHITE>()));
      assert(! state.hasEffectBy(WHITE, state.getKingPosition<BLACK>()));
    }
#endif
    pw.addPv(pv);
  }
}

std::string pv_file(const std::string& pv_base, size_t thread_id) 
{
  std::ostringstream ss;
  ss << pv_base << thread_id << ".gz";
  return ss.str();
}

struct WritePV
{
  std::string pv_filename;
  size_t first, last;
  size_t thread_id;
  const std::string& kisen_filename;
  WritePV(size_t tid, const std::string& pv_base, 
	  size_t f, size_t l, const std::string& kisen)
    : pv_filename(pv_file(pv_base, tid)),
      first(f), last(l), thread_id(tid), kisen_filename(kisen)
  {
    
  }
  void operator()();
};

const int MaxThreads = 64;
double node_count[MaxThreads];

void WritePV::operator()()
{
  PVFileWriter pw(pv_filename.c_str());
  KisenFile kisen_file(kisen_filename.c_str());
  node_count[thread_id] = 0;
  
  //  std::cerr << " pv " << thread_id << " start\n";
  for (size_t i=first; i<last; i++) {
    if (i % 10 == 0) {
      if (i % 100 == 0) {
	if (i)
	  std::cerr << "\n";
	std::cerr << " * " << i << " ";
      }
      else
	std::cerr << ".";
    }
#if 0
  std::cerr << "go quiesce " << i << "\n";
#endif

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
      node_count[thread_id] += quiesce.nodeCount();
      quiesce.clear();
      ApplyMoveOfTurn::doMove(state, moves[j]);
    }
  }
  // std::cerr << " pv " << thread_id << " finish\n";
  std::cerr << "#" << std::flush;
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

  void push_and_clear(size_t tid, list_t& l)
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
	condition.notify_all();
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
  size_t size()
  {
    boost::mutex::scoped_lock lk(mutex);
    return q.size();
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
  std::string filename;
  const std::string& kisen_filename;
  boost::thread *thread;
  size_t thread_id;
public:
  ReadPVShared *shared;
  ReadPV(size_t tid, const std::string& pv_base, const std::string& ikisen_filename)
    : filename(pv_file(pv_base, tid)), kisen_filename(ikisen_filename), thread_id(tid)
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
      while (shared->counter == 0) {
	shared->condition.wait(lk);
      }
      if (shared->counter < 0)
	return;
    }
    // gpsshogi::LogAnalyzer helper(eval.get(), "test-x.txt", "test-y.txt");

    int num_position = 0, num_pv = 0;
    KisenFile kisen_file(kisen_filename.c_str());

    PVFileReader pr(filename.c_str());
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
#if 0
	if (turn_coef*selected.piece_value+300 < turn_coef*sibling.piece_value)
	  continue;
#endif
	vector_t *instance = make(turn_coef, selected, sibling);
	if (instance->size() <= 1) {
	  delete instance;
	  continue;
	}
	// helper.analyzePair(turn_coef, coef, selected, sibling);
	++num_pv;
	l.push_back(instance);
	if (l.size() >= 1024)
	  Q.push_and_clear(thread_id, l);
      }
      if (! l.empty())
	Q.push_and_clear(thread_id, l);
    }
    list_t l;
    l.push_back(new vector_t());
    Q.push_and_clear(thread_id, l);
    // std::cerr << num_position << " positions " << num_pv << " pvs\n";
    boost::mutex::scoped_lock lk(shared->mutex);
    --(shared->counter);
  }
}

boost::ptr_vector<ReadPV> read_thread;

struct QMultiplier : public osl::stat::SparseRegressionMultiplier
{
  mutable vector_t *next_i;
  mutable double next_y;
  mutable size_t finished;
  const size_t split;
  explicit QMultiplier(size_t s, int dim) 
    : osl::stat::SparseRegressionMultiplier(dim, lambda, PieceEval().dimension()), next_i(0), finished(0), split(s)
  {
  }
  bool getVectorX(unsigned int& num_elements,
		  unsigned int *non_zero_indices, 
		  double *non_zero_values) const;
  void newIteration() const
  {
    read_thread[0].restart();
  }
  unsigned int computeXtY(osl::stat::DoubleReader& y, double *xty, double *diag_inv) const
  {
    read_thread[0].restart();
    return osl::stat::SparseRegressionMultiplier::computeXtY(y, xty, diag_inv);
  }
  unsigned int computeXtYDiag(const double *d, osl::stat::DoubleReader& y, double *xty, double *diag_inv) const
  {
    read_thread[0].restart();
    return osl::stat::SparseRegressionMultiplier::computeXtYDiag(d, y, xty, diag_inv);
  }
};

bool QMultiplier::getVectorX(unsigned int& num_elements,
			     unsigned int *non_zero_indices, 
			     double *non_zero_values) const
{
  if (next_i == 0 || next_i->empty()) {
    if (next_i) {
      assert(finished == split);
      finished = 0;
    }
    delete next_i;
    next_i = Q.pop();
    while (next_i->empty()) {
      ++finished;
      assert(finished < split);
      read_thread[finished].restart();
      delete next_i;
      next_i = Q.pop();
    }
  }
  assert(! next_i->empty());
  num_elements = next_i->size() - 1;
  assert((*next_i)[0].first == -1);
  next_y = (*next_i)[0].second;
  assert(next_y == 0.0 || next_y == 1.0);
  for (size_t i=0; i<num_elements; ++i) {
    non_zero_indices[i] = (*next_i)[i+1].first;
    non_zero_values[i] = (*next_i)[i+1].second;
#if 0
    if (false)
      std::cerr << "r " << cur << " " << i << " " << non_zero_indices[i] << " " << non_zero_values[i] << "\n";
#endif
  }
  delete next_i;
  next_i = Q.pop();
  bool finish_one = next_i->empty();
  while (finish_one) {
    if (++finished == split)
      return false;
    read_thread[finished].restart();
    delete next_i;
    next_i = Q.pop();
    finish_one = next_i->empty();
  }
  return true;
}

void learn(size_t split, const valarray_t& y, valarray_t& w)
{
  QMultiplier A(split, eval->dimension());
  SparseIRLS solver(y, &A);
  solver.solve(w);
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
	     size_t kisen_start, size_t num_records, const std::string& kisen_filename)
{
  if (eval_type == "piece") {
    eval.reset(new gpsshogi::PieceEval());
  }
  else if (eval_type == "rich") {
    eval.reset(new gpsshogi::RichEval());
  }
  else if (eval_type == "progress") {
    eval.reset(new gpsshogi::ProgressEval());
  }
  else {
    std::cerr << "unknown eval type " << eval_type << "\n";
    throw std::runtime_error("unknown eval type");
  }

  std::string log_filename = output_prefix + "irls-log.txt";
  std::ofstream olog(log_filename.c_str());
  AggregateStream os(std::cerr, olog);

  std::string pv_base = output_prefix + "pv";
  {
    KisenFile kisen_file(kisen_filename.c_str());
    if (num_records==0)
      num_records=kisen_file.size();
  }
  
  valarray_t w;
  for (size_t i=0; i<num_iteration; ++i) {
    os << "iteration " << i << "\n";
    time_t now = time(0);
    assert(Q.size() == 0);
    os << " start search " << ctime(&now);
    misc::RealTime timer(0);
    double total_node_count = 0.0;
    {
      boost::ptr_vector<boost::thread> threads;
      size_t first = kisen_start;
      for (size_t j=0; j<split; ++j) {
	size_t last = (j+1 == split) ? kisen_start+num_records : first+num_records/split;
	threads.push_back(new boost::thread(WritePV(j, pv_base, first, last, 
						    kisen_filename)));
	first = last;
      }
      for (size_t j=0; j<split; ++j) {
	threads[j].join();
	total_node_count += node_count[j];
      }
    }
    std::cerr << "\n  " << total_node_count << " nodes " << timer.getConsumedInDouble() << " sec "
	      << total_node_count / timer.getConsumedInDouble() << " nodes/sec\n";
    
    now = time(0);
    os << " count " << ctime(&now);
    assert(Q.size() == 0);
    valarray_t y;
    {
      // count x here
      std::vector<double> vy;
      for (size_t j=0; j<split; ++j) {
	read_thread.push_back(new ReadPV(j, pv_base, kisen_filename));
	read_thread[j].restart();
	while (true) {
	  vector_t *instance = Q.pop();
	  if (instance->empty()) {
	    delete instance;
	    break;
	  }
	  vy.push_back((*instance)[0].second);
	  delete instance;
	}
      }
      y.resize(vy.size());
      std::copy(vy.begin(), vy.end(), &y[0]);
    }
    os << " y " << y.size() << "\n";
    assert(Q.size() == 0);
    // std::cerr << "push/pop " << wait_push << " " << wait_pop << "\n";

    now = time(0);
    os << " start irls " << ctime(&now);
    learn(split, y, w);

    eval->setWeight(&w[0]);
    eval->showSummary(std::cerr);
    eval->showSummary(olog);
    {
      std::ostringstream ss;
      ss << output_prefix << "irls-" << i << ".txt";
      eval->save(ss.str().c_str());
    }
    // std::cerr << "push/pop " << wait_push << " " << wait_pop << "\n";
    assert(Q.size() == 0);
  }
  
  time_t now = time(0);
  os << ctime(&now);
  for (size_t j=0; j<split; ++j)
    read_thread[j].join();
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
