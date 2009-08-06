/* qMultiplier.h
 */
#ifndef GPSSHOGI_QMULTIPLIER_H
#define GPSSHOGI_QMULTIPLIER_H
#include "instanceData.h"
#include "osl/stat/sparseRegressionMultiplier.h"
#include "osl/stl/vector.h"
#include <tbb/concurrent_queue.h>
#include <boost/shared_ptr.hpp>
#include <boost/scoped_ptr.hpp>
#include <boost/thread/thread.hpp>
#include <boost/thread/condition.hpp>

namespace gpsshogi
{
  class InstanceData;
  struct TidInstance
  {
    /** thread id */
    int tid;
    /** order in the thread */
    int order;
    boost::shared_ptr<InstanceData> data;
    explicit TidInstance(int t=0, int o=0, 
			 const boost::shared_ptr<InstanceData>& d=boost::shared_ptr<InstanceData>())
      : tid(t), order(o), data(d)
    {
    }
  };
  struct TidInstanceBlock : public osl::vector<TidInstance>
  {
    TidInstanceBlock()
    {
      reserve(instance_block_size);
    }
    ~TidInstanceBlock();
    static int instance_block_size;
  };

  struct Queue : public tbb::concurrent_queue<TidInstanceBlock>
  {
    Queue();
    ~Queue();
  };

  /** 
   * 使いかた: 
   * - RepeatingProducer::Workerを継承し具体くらすを作る
   * - ptr_vector<RepeatingProducer> threads を作成し、Workerを登録
   * - QMultiplierを継承し、 startThread() の中で、threaids[i].restart()を呼ぶ
   */
  class RepeatingProducer
  {
  public:
    class Worker
    {
    public:
      virtual ~Worker();
      virtual void produceSequence()=0;
    };
    /** thread 間の共通データ */
    struct Shared
    {
      boost::mutex mutex;
      boost::condition condition;
      int counter;
      boost::shared_ptr<Worker> worker;
      Shared() : counter(0) {}
    };
    struct WorkerProxy
    {
      Shared *shared;
      explicit WorkerProxy(Shared *s) : shared(s) {}
      void operator()();
    };
  private:
    boost::thread *thread;
    size_t thread_id;
    boost::scoped_ptr<Shared> shared;
  public:
    /** @param worker 所有権委譲 */
    RepeatingProducer(size_t tid, Worker *worker);
    ~RepeatingProducer();

    void restart();
    void join();

    friend class WorkerProxy;
  };

  class QMultiplier : public osl::stat::SparseRegressionMultiplier
  {
    Queue& Q;
    mutable volatile size_t finished;
    mutable TidInstanceBlock next_i;
    const size_t split;
    osl::vector<int>& thread_instance_index;
  public:
    QMultiplier(Queue& q, size_t s, int dim, double lambda, size_t lambda_start,
		osl::vector<int>& i_thread_instance_index);
    ~QMultiplier();
    
    void getVectorXWithID(unsigned int& instance_id,
			  int& num_elements,
			  unsigned int *non_zero_indices, 
			  double *non_zero_values) const;
    void getVectorXWithIDBlock(int& num_filled,
			       osl::vector<unsigned int>& instance_id,
			       osl::vector<int>& num_elements,
			       osl::vector<osl::vector<unsigned int> >& non_zero_indices, 
			       osl::vector<osl::vector<double> >& non_zero_values) const;
    int blockSize() const;
  
    void newIteration() const;
    unsigned int computeXtY(const double *y, double *xty, double *diag_inv) const;
    unsigned int computeXtYDiag(const double *d, const double *y, double *xty, double *diag_inv) const;
  protected:
    virtual void startThread() const=0;
  };
}

#endif /* GPSSHOGI_QMULTIPLIER_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
