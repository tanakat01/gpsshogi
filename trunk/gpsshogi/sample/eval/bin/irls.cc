#include "eval/eval.h"
#include "eval/progress.h"
#include "analyzer.h"
#include "sparseIRLS.h"
#include "pvFile.h"
#include "quiesce.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/record/kisen.h"
#include "osl/state/numEffectState.h"
#include "osl/apply_move/applyMove.h"
#include "osl/apply_move/doUndoMoveLock.h"
#include "osl/progress/effect5x3.h"
#include "osl/misc/realTime.h"
#include "osl/rating/bradleyTerry.h"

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

#define USE_RATING
// #define USE_VALUE_SELECTION

#ifdef USE_RATING
#  include "osl/rating/featureSet.h"
#  include "osl/rating/ratingEnv.h"
static const osl::rating::FeatureSet& feature_set()
{
  static osl::rating::StandardFeatureSet feature_set;
  return feature_set;
}
#endif

namespace po = boost::program_options;
using namespace osl;
using namespace gpsshogi;
typedef std::valarray<double> valarray_t;

void analyze(size_t split, const std::string& output_prefix, 
	     size_t start_id, size_t num_records,
	     const std::string& kisen_filename,
	     const std::string& initial_file,
	     int cross_start,
	     int max_progress,
	     bool high_rating_only);

boost::scoped_ptr<gpsshogi::Eval> my_eval;
std::string eval_type;
size_t num_iteration;
double lambda;
size_t min_rating = 1500;
size_t min_activity = 200;

int main(int argc, char **argv)
{
  nice(20);
  
  size_t kisen_start, num_records;
  size_t num_cpus;
  std::string output_prefix;
  std::string kisen_filename;
  std::string initial_value;
  po::options_description options("all_options");
  int cross_start;
  int max_progress;
  bool high_rating_only;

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
     "evaluation function (piece, rich0, rich1)")
    ("lambda",
     po::value<double>(&lambda)->default_value(0),
     "lambda for l2 regularization")
    ("initial-value-file,f",
     po::value<std::string>(&initial_value)->default_value(""),
     "File with initial eval values")
    ("max-progress",
     po::value<int>(&max_progress)->default_value(6),
     "When non-negative, only use states where progress is less than this "
      "value.")
    ("high-rating-only",
     po::value<bool>(&high_rating_only)->default_value(true),
      "When true only consider plays where both player have at least "
      "1500 rating value")
    ("cross-validation-start",
     po::value<int>(&cross_start)->default_value(200000),
     "Start ID of record in kisen file to do cross validation")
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
#ifdef USE_RATING
  feature_set();		// initialize
#endif
  analyze(num_cpus, output_prefix, kisen_start, num_records,
	  kisen_filename, initial_value, cross_start,
	  max_progress, high_rating_only);
}

const int MaxThreads = 64;
static stat::Average werrors[MaxThreads];

void 
writePv(PVFileWriter& pw, int record_id, int position_id, 
	Quiesce& quiesce, NumEffectState& state, Move best_move,
	int thread_id, bool cross_validation)
{
  double cur_errors = 0.0;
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

  if (! cross_validation) {
    pw.newPosition(record_id, position_id);
    pw.addPv(pv);
  }
#if 0
  std::cerr << "go quiesce " << record_id << " " << position_id
	    << "\n";
#endif

  MoveVector moves;
#ifdef USE_RATING
  if (! cross_validation) {
    static int randomness = 0;
    ++randomness;
    MoveLogProbVector rmoves;
    RatingEnv env;
    env.make(state);
    feature_set().generateLogProb(state, env, 2000, rmoves);
    size_t i=0;
    for (; i<8 && i<rmoves.size(); ++i)
      moves.push_back(rmoves[i].getMove());
    for (; i<16 && i<rmoves.size(); ++i)
      if ((i+randomness) % 3 != 0)
	moves.push_back(rmoves[i].getMove());
    for (; i<32 && i<rmoves.size(); ++i)
      if ((i+randomness) % 2 == 0)
	moves.push_back(rmoves[i].getMove());
    for (; i<64 && i<rmoves.size(); ++i)
      if ((i+randomness) % 4 == 0)
	moves.push_back(rmoves[i].getMove());
    for (;i<rmoves.size(); ++i)
      if ((i+randomness) % 8 == 0)
	moves.push_back(rmoves[i].getMove());
  }
  else {
    LegalMoves::generate(state, moves);
  }
#else
  LegalMoves::generate(state, moves);
#endif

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
    const int turn_coef = (state.getTurn() == BLACK) ? 1 : -1;
    if (cross_validation)
      cur_errors += SigmoidUtil::tx((value - best_value)*turn_coef);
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
    if (! cross_validation)
      pw.addPv(pv);
  }
  if (cross_validation)
    werrors[thread_id].add(cur_errors);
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
  int max_progress;
  bool high_rating_only;
  bool cross_validation;
  WritePV(size_t tid, const std::string& pv_base, 
	  size_t f, size_t l, const std::string& kisen,
	  int progress,
	  bool high_rating,
	  bool cross_validation_mode=false)
    : pv_filename(pv_file(pv_base, tid)),
      first(f), last(l), thread_id(tid), kisen_filename(kisen),
      max_progress(progress),
      high_rating_only(high_rating),
      cross_validation(cross_validation_mode)
  {
  }
  void operator()();
};

double node_count[MaxThreads];
static int cross_validation_randomness = 1;
const size_t cross_start = 8000; 
int skip_by_rating=0;

void WritePV::operator()()
{
  PVFileWriter pw(pv_filename.c_str());
  KisenFile kisen_file(kisen_filename.c_str());
  KisenIpxFile ipx(rating::BradleyTerry::makeIpx(kisen_filename));
  node_count[thread_id] = 0;
  
  //  std::cerr << " pv " << thread_id << " start\n";
  for (size_t i=first; i<last; i++) {
    if (cross_validation) {
      if (i % 4)
	continue;
      // ++cross_validation_randomness;
    }    
    if (i % 100 == 0) {
      if (i % ((thread_id == 0) ? 500 : 1000) == 0) {
#if 0
	if (i && i!=cross_start)
	  std::cerr << "\n";
#endif
	std::cerr << i << " ";
      }
      else
	std::cerr << ".";
    }
    if (high_rating_only && (ipx.getRating(i, BLACK) < min_rating 
			     || ipx.getRating(i, WHITE) < min_rating)) {
      ++skip_by_rating;
      continue;
    }
#if 0
  std::cerr << "go quiesce " << i << "\n";
#endif

    NumEffectState state(kisen_file.getInitialState());
    const vector<Move> moves=kisen_file.getMoves(i);

    Quiesce quiesce(my_eval.get(), 1, 4); 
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
      progress::Effect5x3 progress(state);
      if (progress.progress16().value() > max_progress)
	break;
      if (! cross_validation || (j+cross_validation_randomness) % 4 == 0)
	writePv(pw, i, j, quiesce, state, moves[j], thread_id, cross_validation);
      node_count[thread_id] += quiesce.nodeCount();
      quiesce.clear();
      ApplyMoveOfTurn::doMove(state, moves[j]);
    }
  }
  // std::cerr << " pv " << thread_id << " finish\n";
  std::cerr << "#" << std::flush;
}

typedef vector<std::pair<int,double> > vector_t;
struct TidInstance
{
  /** thread id */
  int tid;
  /** order in the thread */
  int order;
  vector_t *data;
  explicit TidInstance(int t=0, int o=0, vector_t *d=0) : tid(t), order(o), data(d)
  {
  }
};
typedef std::list<TidInstance> list_t;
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
  TidInstance pop()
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
    TidInstance v = reading.front();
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

vector<size_t> activity_count;
volatile bool counting_activity = false;
vector_t *make(double turn_coef, const MoveData& selected, const MoveData& sibling)
{
  vector_t *instance = new vector_t;
  instance->reserve(selected.diffs.size()+sibling.diffs.size()+1);
  instance->push_back(std::make_pair(-1, 1-std::max(0.0, turn_coef)));
  
  MoveData::vector_t::const_iterator p = sibling.diffs.begin();
  MoveData::vector_t::const_iterator q = selected.diffs.begin();

  while (p != sibling.diffs.end() && q != selected.diffs.end()) {
    if (! counting_activity) {
      if (activity_count[p->first] < min_activity) {
	++p;
	continue;
      }
      if (activity_count[q->first] < min_activity) {
	++q;
	continue;
      }
    }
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

/** Sharedとはあるが自分のthread専用 */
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
    // gpsshogi::LogAnalyzer helper(my_eval.get(), "test-x.txt", "test-y.txt");

    int num_position = 0, num_pv = 0, order = 0;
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
      Analyzer::analyzeLeaf(state, pv, *my_eval, selected);

      list_t l;
      while (pr.readPv(pv)) {
	Analyzer::analyzeLeaf(state, pv, *my_eval, sibling);

	const int turn_coef = (state.getTurn() == BLACK) ? 1 : -1;
	const double coef = SigmoidUtil::tpx((sibling.value - selected.value)*turn_coef);
      
	if (fabs(coef) <= SigmoidUtil::eps)		// shortcut
	  continue;
#ifdef USE_VALUE_SELECTION
	if (abs(selected.value - sibling.value) > 800)
	  continue;
#endif
	vector_t *instance = make(turn_coef, selected, sibling);
	if (instance->size() <= 1) {
	  delete instance;
	  continue;
	}
	// helper.analyzePair(turn_coef, coef, selected, sibling);
	++num_pv;
	l.push_back(TidInstance(thread_id, order++, instance));
	if (l.size() >= 1024)
	  Q.push_and_clear(thread_id, l);
      }
      if (! l.empty())
	Q.push_and_clear(thread_id, l);
    }
    list_t l;
    l.push_back(TidInstance(thread_id, order++, new vector_t()));
    Q.push_and_clear(thread_id, l);
    // std::cerr << num_position << " positions " << num_pv << " pvs\n";
    boost::mutex::scoped_lock lk(shared->mutex);
    --(shared->counter);
  }
}

boost::ptr_vector<ReadPV> read_thread;
vector<int> read_thread_index;

struct QMultiplier : public osl::stat::SparseRegressionMultiplier
{
  mutable TidInstance next_i;
  mutable double next_y;
  mutable size_t finished;
  const size_t split;
  explicit QMultiplier(size_t s, int dim) 
    : osl::stat::SparseRegressionMultiplier(dim, lambda, my_eval->lambdaStart()), 
      finished(0), split(s)
  {
    setSplit(split);
  }
  bool getVectorXWithID(unsigned int& instance_id,
			unsigned int& num_elements,
			unsigned int *non_zero_indices, 
			double *non_zero_values) const;
  void newIteration() const
  {
    // std::cerr << "push/pop " << wait_push << " " << wait_pop << "\n";
    std::cerr << '*';
    for (size_t i=0; i<split; ++i)
      read_thread[i].restart();
    // read_thread[0].restart();
  }
  unsigned int computeXtY(const double *y, double *xty, double *diag_inv) const
  {
    for (size_t i=0; i<split; ++i)
      read_thread[i].restart();
    // read_thread[0].restart();
    return osl::stat::SparseRegressionMultiplier::computeXtY(y, xty, diag_inv);
  }
  unsigned int computeXtYDiag(const double *d, const double *y, double *xty, double *diag_inv) const
  {
    for (size_t i=0; i<split; ++i)
      read_thread[i].restart();
    // read_thread[0].restart();
    return osl::stat::SparseRegressionMultiplier::computeXtYDiag(d, y, xty, diag_inv);
  }
};

bool QMultiplier::getVectorXWithID(unsigned int& instance_id,
				   unsigned int& num_elements,
				   unsigned int *non_zero_indices, 
				   double *non_zero_values) const
{
  if (next_i.data == 0 || next_i.data->empty()) {
    if (next_i.data) {
      assert(finished == split);
      finished = 0;
    }
    delete next_i.data;
    next_i = Q.pop();
    while (next_i.data->empty()) {
      ++finished;
      assert(finished < split);
      // read_thread[finished].restart();
      delete next_i.data;
      next_i = Q.pop();
    }
  }
  assert(! next_i.data->empty());
  instance_id = next_i.order + read_thread_index[next_i.tid];
  num_elements = next_i.data->size() - 1;
  assert((*next_i.data)[0].first == -1);
  next_y = (*next_i.data)[0].second;
  assert(next_y == 0.0 || next_y == 1.0);
  for (size_t i=0; i<num_elements; ++i) {
    non_zero_indices[i] = (*next_i.data)[i+1].first;
    non_zero_values[i] = (*next_i.data)[i+1].second;
#if 0
    if (false)
      std::cerr << "r " << cur << " " << i << " " << non_zero_indices[i] << " " << non_zero_values[i] << "\n";
#endif
  }
  delete next_i.data;
  next_i = Q.pop();
  bool finish_one = next_i.data->empty();
  while (finish_one) {
    if (++finished == split)
      return false;
    // read_thread[finished].restart();
    delete next_i.data;
    next_i = Q.pop();
    finish_one = next_i.data->empty();
  }
  return true;
}

void learn(size_t split, const valarray_t& y, valarray_t& w)
{
  QMultiplier A(split, my_eval->dimension());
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

valarray_t makeY(size_t split, const std::string& pv_base, const std::string& kisen_filename)
{
  counting_activity = true;
  std::fill(activity_count.begin(), activity_count.end(), 0);
  valarray_t y;

  // count x here
  // note: sequential here
  std::vector<double> vy[split];
  size_t stopped = 0;
  for (size_t j=0; j<split; ++j)
    read_thread[j].restart();

  while (true) {
    TidInstance instance = Q.pop();
    if (instance.data->empty()) {
      delete instance.data;
      if (++stopped == split)
	break;
      continue;
    }
    vy[instance.tid].push_back((*instance.data)[0].second);
    for (size_t i=1; i<instance.data->size(); ++i)
      ++activity_count[(*instance.data)[i].first];
    delete instance.data;
  }

  counting_activity = false;

  size_t total_size = 0;
  for (size_t j=0; j<split; ++j) {
    read_thread_index[j] = total_size;
    total_size+=vy[j].size();
  }
  y.resize(total_size);

  size_t cur = 0;
  for (size_t j=0; j<split; ++j) {
    std::copy(vy[j].begin(), vy[j].end(), &y[0]+cur);
    cur += vy[j].size();
  }

  return y;
}

void analyze(size_t split, const std::string& output_prefix, 
	     size_t kisen_start, size_t num_records,
	     const std::string& kisen_filename,
	     const std::string& initial_file,
	     int cross_start, 
	     int max_progress,
	     bool high_rating_only)
{
  if (eval_type == "piece") {
    my_eval.reset(new gpsshogi::PieceEval());
  }
  else if (eval_type == "rich0") {
    my_eval.reset(new gpsshogi::RichEval(0));
  }
  else if (eval_type == "rich1") {
    my_eval.reset(new gpsshogi::RichEval(1));
  }
  else if (eval_type == "frich0") {
    my_eval.reset(new gpsshogi::RichEval(0, true));
  }
  else if (eval_type == "frich1") {
    my_eval.reset(new gpsshogi::RichEval(1, true));
  }
  else if (eval_type == "frich2") {
    my_eval.reset(new gpsshogi::RichEval(2, true));
  }
  else if (eval_type == "prich0") {
    my_eval.reset(new gpsshogi::ProgressRichEval(0));
  }
  else if (eval_type == "prich1") {
    my_eval.reset(new gpsshogi::ProgressRichEval(1));
  }
  else if (eval_type == "prich2") {
    my_eval.reset(new gpsshogi::ProgressRichEval(2));
  }
  else if (eval_type == "progress") {
    my_eval.reset(new gpsshogi::ProgressEval());
  }
  else {
    std::cerr << "unknown eval type " << eval_type << "\n";
    throw std::runtime_error("unknown eval type");
  }
  std::cerr << "dimension " << my_eval->dimension() << " max-active " << my_eval->maxActive() << "\n";
  if (!initial_file.empty()) {
    my_eval->load(initial_file.c_str());
  }

  activity_count.resize(my_eval->dimension());

  std::string log_filename = output_prefix + eval_type + "-irls-log.txt";
  std::ofstream olog(log_filename.c_str());
  AggregateStream os(std::cerr, olog);

  std::string pv_base = output_prefix + "pv";
  {
    KisenFile kisen_file(kisen_filename.c_str());
    if (num_records==0)
      num_records=kisen_file.size();
  }
  read_thread_index.resize(split);
  for (size_t j=0; j<split; ++j)
    read_thread.push_back(new ReadPV(j, pv_base, kisen_filename));
  
  valarray_t w, old_w(my_eval->dimension()), scaled_w(my_eval->dimension());
  my_eval->saveWeight(&old_w[0]);
  for (size_t i=0; i<num_iteration+1; ++i) {
    os << "iteration " << i << "\n";
    time_t now = time(0);
    assert(Q.size() == 0);
    os << " cross varidation " << ctime(&now);
    {
      const size_t cross_num = num_records;
      boost::ptr_vector<boost::thread> threads;
      size_t first = cross_start;
      for (size_t j=0; j<split; ++j) {
	werrors[j].clear();
	size_t last = (j+1 == split) ? cross_start+cross_num : first+cross_num/split;
	threads.push_back(new boost::thread(WritePV(j, pv_base, first, last, 
						    kisen_filename,
						    max_progress,
						    high_rating_only, true)));
	first = last;
      }
      for (size_t j=0; j<split; ++j) {
	threads[j].join();
	if (j)
	  werrors[0].merge(werrors[j]);
      }
      std::cerr << "\n  mean errors in search " << werrors[0].getAverage() << "\n";
      olog << "\n  mean errors in search " << werrors[0].getAverage() << "\n";
    }
    if (i == num_iteration)
      break;
    now = time(0);
    os << " start search " << ctime(&now);
    skip_by_rating = 0;
    misc::RealTime timer(0);
    double total_node_count = 0.0;
    double consumed = clock();
    {
      boost::ptr_vector<boost::thread> threads;
      size_t first = kisen_start;
      for (size_t j=0; j<split; ++j) {
	size_t last = (j+1 == split) ? kisen_start+num_records : first+num_records/split;
	threads.push_back(new boost::thread(WritePV(j, pv_base, first, last, 
						    kisen_filename,
						    max_progress,
						    high_rating_only)));
	first = last;
      }
      for (size_t j=0; j<split; ++j) {
	threads[j].join();
	total_node_count += node_count[j];
      }
    }
    consumed = clock() - consumed;
    std::cerr << "\n  " << total_node_count << " nodes " << timer.getConsumedInDouble() << " sec "
	      << total_node_count / timer.getConsumedInDouble() << " nodes/sec\n";
    std::cerr << "  cpu time " << consumed / CLOCKS_PER_SEC 
	      << "  skip by rating " << skip_by_rating << "\n";
    
    now = time(0);
    os << " count " << ctime(&now);
    assert(Q.size() == 0);
    valarray_t y = makeY(split, pv_base, kisen_filename);
    os << " y " << y.size() << "\n";
    assert(Q.size() == 0);
    std::cerr << " piece activity";
    for (size_t j=0; j<std::min((size_t)16,my_eval->lambdaStart()); ++j)
      std::cerr << "  " << activity_count[j];
    std::cerr << "\n";
    size_t skip_by_activity = 0, zero_activity = 0;
    for (size_t j=0; j<activity_count.size(); ++j) {
      if (activity_count[j] < min_activity)
	++skip_by_activity;
      if (activity_count[j] == 0)
	++zero_activity;
    }
    std::cerr << " #features whose activity is 0 = "
	      << zero_activity
	      << " (" << 100.0*zero_activity/my_eval->dimension() << "%)\n";
    std::cerr << " #ignored features whose activity < "
	      << min_activity << " = " << skip_by_activity 
	      << " (" << 100.0*skip_by_activity/my_eval->dimension() << "%)\n";
    // std::cerr << "push/pop " << wait_push << " " << wait_pop << "\n";

    now = time(0);
    os << " start irls " << ctime(&now);
    consumed = clock();
    learn(split, y, w);
    consumed = clock() - consumed;
    std::cerr << "  cpu time " << consumed / CLOCKS_PER_SEC << "\n";

    my_eval->setWeight(&w[0]);
    my_eval->showSummary(std::cerr);
    my_eval->showSummary(olog);
    {
      std::ostringstream ss;
      ss << output_prefix << eval_type + "-irls-" << i << ".txt";
      my_eval->save(ss.str().c_str());
    }
    // std::cerr << "push/pop " << wait_push << " " << wait_pop << "\n";
    assert(Q.size() == 0);
    my_eval->saveWeight(&scaled_w[0]);	// after scaling
    old_w -= scaled_w;
    old_w = abs(old_w);
    std::cerr << "weight change: max " << old_w.max() << " ave. " << old_w.sum()/old_w.size()
	      << "\n";
    old_w = scaled_w;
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
