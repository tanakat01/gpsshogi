/* qMultiplier.cc
 */
#include "qMultiplier.h"

/* ------------------------------------------------------------------------- */
int gpsshogi::TidInstanceBlock::instance_block_size = 16;
gpsshogi::TidInstanceBlock::~TidInstanceBlock()
{
}

/* ------------------------------------------------------------------------- */
gpsshogi::Queue::Queue() 
{
  this->set_capacity(1024);
}

gpsshogi::Queue::~Queue() 
{
}
/* ------------------------------------------------------------------------- */

gpsshogi::RepeatingProducer::
Worker::~Worker()
{
}

gpsshogi::
RepeatingProducer::RepeatingProducer(size_t tid, Worker *worker) 
  : thread_id(tid)
{
  shared.reset(new Shared);
  shared->worker.reset(worker);
  thread = new boost::thread(WorkerProxy(shared.get()));
}

gpsshogi::
RepeatingProducer::~RepeatingProducer()
{
}

void gpsshogi::
RepeatingProducer::restart() 
{
  boost::mutex::scoped_lock lk(shared->mutex);
  ++(shared->counter);
  shared->condition.notify_one();
}

void gpsshogi::
RepeatingProducer::join()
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

void gpsshogi::
RepeatingProducer::WorkerProxy::operator()()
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

    shared->worker->produceSequence();

    boost::mutex::scoped_lock lk(shared->mutex);
    --(shared->counter);
  }
}

/* ------------------------------------------------------------------------- */
gpsshogi::QMultiplier::
QMultiplier(Queue& q, size_t s, int dim, double lambda, size_t lambda_start,
	    osl::vector<int>& i_thread_instance_index) 
  : osl::stat::SparseRegressionMultiplier(dim, lambda, lambda_start), 
    Q(q), finished(0), split(s), thread_instance_index(i_thread_instance_index)
{
  setSplit(split);
}

gpsshogi::QMultiplier::
~QMultiplier()
{
}

int gpsshogi::QMultiplier::blockSize() const
{
  return TidInstanceBlock::instance_block_size; 
}

void gpsshogi::
QMultiplier::newIteration() const
{
  startThread();
}
unsigned int gpsshogi::
QMultiplier::computeXtY(const double *y, double *xty, double *diag_inv) const
{
  startThread();
  return osl::stat::SparseRegressionMultiplier::computeXtY(y, xty, diag_inv);
}
unsigned int gpsshogi::
QMultiplier::computeXtYDiag(const double *d, const double *y, double *xty, double *diag_inv) const
{
  startThread();
  return osl::stat::SparseRegressionMultiplier::computeXtYDiag(d, y, xty, diag_inv);
}

void gpsshogi::
QMultiplier::getVectorXWithIDBlock(int& num_filled,
				   osl::vector<unsigned int>& instance_id,
				   osl::vector<int>& num_elements,
				   osl::vector<osl::vector<unsigned int> >& non_zero_indices, 
				   osl::vector<osl::vector<double> >& non_zero_values) const
{
  Q.pop(next_i);
  for (bool finish_one=next_i.empty();
       finish_one;
       Q.pop(next_i), finish_one = next_i.empty())
  {
    if (++finished == split) {
      num_filled = 0;
      finished = 0;
      return;
    }    
  }

  num_filled = next_i.size();
  for (size_t i=0; i<next_i.size(); ++i) {
    instance_id[i] = next_i[i].order + thread_instance_index[next_i[i].tid];
    num_elements[i] = next_i[i].data->index.size();
    std::swap(next_i[i].data->index, non_zero_indices[i]);
    std::swap(next_i[i].data->value, non_zero_values[i]);
  }
}

void gpsshogi::
QMultiplier::getVectorXWithID(unsigned int& instance_id,
			      int& num_elements,
			      unsigned int *non_zero_indices, 
			      double *non_zero_values) const
{
  if (next_i.empty()) {
    Q.pop(next_i);
    for (bool finish_one=next_i.empty();
	 finish_one;
	 Q.pop(next_i), finish_one = next_i.empty())
    {
      // std::cerr << " #" << finished;
      if (++finished == split) {
	num_elements = -1;
	finished = 0;
	return;
      }    
    }
  }
  assert(next_i.size());
  {
    int i = next_i.size()-1;
    instance_id = next_i[i].order + thread_instance_index[next_i[i].tid];
    num_elements = next_i[i].data->index.size();
    std::copy(next_i[i].data->index.begin(), next_i[i].data->index.end(),
	      non_zero_indices);
    std::copy(next_i[i].data->value.begin(), next_i[i].data->value.end(),
	      non_zero_values);
  }
  next_i.pop_back();
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
