/* supervised.cc
 */
#include "eval/eval.h"
#include "eval/evalFactory.h"
#include "sparseIRLS.h"
#include "qMultiplier.h"
#include "osl/record/kisen.h"
#include "osl/record/csa.h"
#include "osl/state/numEffectState.h"
#include "osl/apply_move/applyMove.h"
#include "osl/misc/milliSeconds.h"
#include "osl/rating/bradleyTerry.h"
#include <boost/program_options.hpp>
#include <boost/scoped_ptr.hpp>
#include <iostream>
#include <cstdio>
namespace po = boost::program_options;
using namespace osl;
using namespace gpsshogi;
typedef std::valarray<double> valarray_t;

std::string kisen_filename, kisen_result_filename;
std::string eval_type, initial_value_file, output_prefix;
size_t kisen_start, num_records, num_cpus, num_iteration, min_rating, min_frequency=200;
int irls_limit = 16, instance_block_size;
bool adjust_y;
double lambda;

void learn();

int main(int argc, char **argv)
{
  po::options_description options("all_options");
  options.add_options()
    ("kisen-file,k", po::value<std::string>(&kisen_filename),
     "filename for records to be analyzed")
    ("kisen-result,K", po::value<std::string>(&kisen_result_filename),
     "filename that contains winner and moves where checkmate found for each record")
    ("eval,e",
     po::value<std::string>(&eval_type)->default_value(std::string("piece")),
     "evaluation function (piece, rich0, rich1)")
    ("kisen-start",
     po::value<size_t>(&kisen_start)->default_value(0),
     "start id of kisen records")
    ("num-records,n",
     po::value<size_t>(&num_records)->default_value(10),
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
    ("lambda",
     po::value<double>(&lambda)->default_value(0),
     "lambda for l2 regularization")
    ("initial-value-file,f",
     po::value<std::string>(&initial_value_file)->default_value(""),
     "File with initial eval values")
    ("min-rating",
     po::value<size_t>(&min_rating)->default_value(1500),
      "only consider plays where the winner have at least "
      "1500 rating value")
    ("instance-block-size",
     po::value<int>(&instance_block_size)->default_value(32),
     "less lock contention achieved by larger value, but more memory used especially with large dimension")
    ("adjust-y-by-progress",
     po::value<bool>(&adjust_y)->default_value(0),
     "use (1+-progress)*0.5 instead of 1 for win/loss positions")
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
  
  if (kisen_filename == "" && kisen_result_filename == "") {
    kisen_filename = "../../../data/kisen/01.kif";
    kisen_result_filename = "../../../data/kisen/result/all.txt";
  }
  TidInstanceBlock::instance_block_size = instance_block_size;

  learn();
}



struct KisenResult
{
  Player winner;
  size_t moves;  

  KisenResult() : moves(-1)
  {
  }
  bool checkmateFound() const { return moves != (size_t)-1; }
};
vector<KisenResult> kisen_result;

void read_kisen_result()
{
  FILE *fp = fopen(kisen_result_filename.c_str(), "r");
  if (! fp) {
    std::cerr << "could not open file " << kisen_result_filename << std::endl;
    return;
  }
  char line[1024];
  while (fgets(line, 1023, fp)) {
    KisenResult r;
    r.winner = record::csa::charToPlayer(line[0]);
    char dummy;
    int moves;
    if (sscanf(line, "%c %d", &dummy, &moves) == 2)
      r.moves = moves;
    kisen_result.push_back(r);
  }
  fclose(fp);
  std::cerr << "read " << kisen_result.size() << " kisen results\n";
}



const int MaxThreads = 64;
Queue Q;

vector<size_t> frequency;
volatile bool counting_frequency = false;
boost::ptr_vector<RepeatingProducer> producer_thread;
vector<int> instance_thread_index;
boost::scoped_ptr<gpsshogi::Eval> my_eval;

class SupervisedProducer : public RepeatingProducer::Worker
{
protected:
  int thread_id;
public:
  SupervisedProducer(size_t tid) : thread_id(tid)
  {
  }
  void produceSequence();
  virtual void produce(const NumEffectState& state, double y,
		       InstanceData& out)=0;
};

int skip_by_rating = 0, skip_by_game_result = 0;
void SupervisedProducer::produceSequence()
{
  int order = 0;

  KisenFile kisen_file(kisen_filename.c_str());
  KisenIpxFile ipx(rating::BradleyTerry::makeIpx(kisen_filename));

  TidInstanceBlock block;
  InstanceData instance;

  const size_t record_block_size = num_records / num_cpus;
  const size_t my_kisen_first = kisen_start + record_block_size*thread_id;
  const size_t my_kisen_last = (thread_id+1 == (int)num_cpus) 
    ? kisen_start+num_records : my_kisen_first + record_block_size;

  for (size_t i=my_kisen_first; i<my_kisen_last; ++i) {
    if (min_rating && ipx.getRating(i, kisen_result[i].winner) < min_rating) {
      ++skip_by_rating;
      continue;
    }
    if (! kisen_result[i].checkmateFound()) {
      ++skip_by_game_result;
      continue;
    }
    NumEffectState state(kisen_file.getInitialState());
    vector<Move> moves = kisen_file.getMoves(i);
    assert(kisen_result[i].moves <= moves.size());
    for (size_t j=0; j<kisen_result[i].moves; ++j) {
      ApplyMoveOfTurn::doMove(state, moves[j]);

      double progress = adjust_y ? (0.5*j / kisen_result[i].moves) : 0.5;
      double y = (kisen_result[i].winner == BLACK ? 0.5+progress : 0.5-progress); // experiments ?
      produce(state, y, instance);
      if (instance.index.empty())
	continue;
      block.push_back(TidInstance(thread_id, order++, 
				  boost::shared_ptr<InstanceData>(new InstanceData(instance))));
      if ((int)block.size() == TidInstanceBlock::instance_block_size) {
	Q.push(block);
	block.clear();
      }
    }
  }
  if (block.size()) {
    Q.push(block);
    block.clear();
  }
  Q.push(block);		// sentinel
}

// todo
// - pv?
// - sibling
// - decay by progress

class DirectProducer : public SupervisedProducer
{
public:
  DirectProducer(size_t tid) : SupervisedProducer(tid)
  {
  }
  void produce(const NumEffectState& state, double y,
	       InstanceData& out);
};

void DirectProducer::produce(const NumEffectState& state, double y,
			     InstanceData& out)
{
  double value;
  vector<std::pair<int, double> > data;
  data.reserve(my_eval->maxActive()*2);
  my_eval->features(state, value, data);

  out.clear();
  out.y = y; 
  
  for (size_t i=0; i<data.size(); ++i) {
    if (! counting_frequency
	&& frequency[data[i].first] < min_frequency)
      continue;
    out.index.push_back(data[i].first);
    out.value.push_back(data[i].second);
  }
}

class QMultiplierSupervised : public QMultiplier
{
  size_t split;
public:
  explicit QMultiplierSupervised(size_t s)
    : QMultiplier(::Q, s, my_eval->dimension(), lambda, my_eval->lambdaStart(),
		  instance_thread_index),
      split(s)
  {
  }
  void startThread() const
  {
    for (size_t i=0; i<split; ++i)
      producer_thread[i].restart();
  }
  void newIteration() const
  {
    std::cerr << '*';
    QMultiplier::newIteration();
  }
};


valarray_t makeY(size_t split)
{
  counting_frequency = true;
  std::fill(frequency.begin(), frequency.end(), 0);
  valarray_t y;

  // count x here
  skip_by_rating = 0, skip_by_game_result = 0;
  std::vector<double> vy[split];
  size_t stopped = 0;
  for (size_t j=0; j<split; ++j)
    producer_thread[j].restart();

  while (true) {
    TidInstanceBlock instance; Q.pop(instance);
    if (instance.empty()) {
      if (++stopped == split)
	break;
      continue;
    }
    for (size_t j=0; j<instance.size(); ++j) {
      vy[instance[j].tid].push_back(instance[j].data->y);
      for (size_t i=0; i<instance[j].data->index.size(); ++i)
	++frequency[instance[j].data->index[i]];
    }
  }
  std::cerr << " skip_by_rating = " << skip_by_rating
	    << " skip_by_game_result = " << skip_by_game_result << std::endl;

  counting_frequency = false;

  size_t total_size = 0;
  for (size_t j=0; j<split; ++j) {
    instance_thread_index[j] = total_size;
    total_size+=vy[j].size();
  }
  y.resize(total_size);

  size_t cur = 0;
  for (size_t j=0; j<split; ++j) {
    std::copy(vy[j].begin(), vy[j].end(), &y[0]+cur);
    cur += vy[j].size();
    std::cerr << "  " << j << " " << 100.0*vy[j].size() / total_size << "%";
  }
  std::cerr << std::endl;
  return y;
}

void learn()
{
  read_kisen_result();

  // init
  my_eval.reset(gpsshogi::EvalFactory::newEval(eval_type));
  if (my_eval == NULL) {
    std::cerr << "unknown eval type " << eval_type << "\n";
    throw std::runtime_error("unknown eval type");
  }
  std::cerr << "dimension " << my_eval->dimension() << " max-active " << my_eval->maxActive() << "\n";
  if (!initial_value_file.empty())
    my_eval->load(initial_value_file.c_str());
  frequency.resize(my_eval->dimension());

  instance_thread_index.resize(num_cpus);
  for (size_t j=0; j<num_cpus; ++j)
    producer_thread.push_back(new RepeatingProducer(j, new DirectProducer(j)));

  valarray_t w, old_w(my_eval->dimension()), scaled_w(my_eval->dimension());
  my_eval->saveWeight(&old_w[0]);

  // frequency, y
  time_t now = time(0);
  std::cerr << "start count " << ctime(&now);
  MilliSeconds timer = MilliSeconds::now();
  double consumed = clock();
  valarray_t y = makeY(num_cpus);
  std::cerr << " y " << y.size() << "\n";
  assert(Q.size() == 0);
  std::cerr << " piece activity";
  for (size_t j=0; j<std::min((size_t)16,my_eval->lambdaStart()); ++j)
    std::cerr << "  " << frequency[j];
  std::cerr << "\n";
  size_t skip_by_frequency = 0, zero_frequency = 0;
  for (size_t j=0; j<frequency.size(); ++j) {
    if (frequency[j] < min_frequency)
      ++skip_by_frequency;
    if (frequency[j] == 0)
      ++zero_frequency;
  }
  std::cerr << " #features whose activity is 0 = "
	    << zero_frequency
	    << " (" << 100.0*zero_frequency/my_eval->dimension() << "%)\n";
  std::cerr << " #ignored features whose activity < "
	    << min_frequency << " = " << skip_by_frequency 
	    << " (" << 100.0*skip_by_frequency/my_eval->dimension() << "%)\n";

  // irls
  now = time(0);
  std::cerr << "start irls " << ctime(&now);
  consumed = clock();
  {
    QMultiplierSupervised A(num_cpus);
    SparseIRLS solver(y, &A);
    solver.solve(w, irls_limit);
  }
  consumed = clock() - consumed;
  std::cerr << "  cpu time " << consumed / CLOCKS_PER_SEC << "\n";

  my_eval->setWeight(&w[0]);
  my_eval->showSummary(std::cerr);
  {
    std::ostringstream ss;
    ss << output_prefix << eval_type + "-supervised.txt";
    my_eval->save(ss.str().c_str());
  }
  assert(Q.size() == 0);
  my_eval->saveWeight(&scaled_w[0]);	// after scaling
  old_w -= scaled_w;
  old_w = abs(old_w);
  std::cerr << "weight change: max " << old_w.max() << " ave. " << old_w.sum()/old_w.size()
     << "\n";
  now = time(0);
  std::cerr << ctime(&now);
  
  for (size_t j=0; j<num_cpus; ++j)
    producer_thread[j].join();
}


// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
