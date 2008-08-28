/* l1Ball.h
 */
#ifndef _L1BALL_H
#define _L1BALL_H

#include <valarray>

namespace gpsshogi
{
  class InstanceData;
  /**
   * http://www.conflate.net/icml/paper/2008/361
   */
  class L1Ball
  {
  public:
    typedef std::valarray<double> valarray_t;
  private:
    double eta0, tolerance, mean_abs_weight, eta_increment;
    int max_iteration;

    int last_iteration;
    double last_error;
    valarray_t last_eta;
  public:
    L1Ball();
    virtual ~L1Ball();

    void solve(valarray_t& w);
    void setEta0(double new_eta0) { eta0 = new_eta0; }
    void setEtaIncrement(double new_eta_increment) { eta_increment = new_eta_increment; }
    void setTolerance(double new_tolerance) { tolerance = new_tolerance; }
    void setMaxIteration(double new_max_iteration) { max_iteration = new_max_iteration; }
    void setMeanAbsWeight(double new_mean_abs_weight) { mean_abs_weight = new_mean_abs_weight; }

    int lastIteration() const { return last_iteration; }
    double lastError() const { return last_error; }
    const valarray_t& lastEta() const { return last_eta; }

    static double l1norm(const valarray_t&);
  protected:
    virtual void iterationHead(int i, const valarray_t& w, double prev_error);
    virtual void makeGradient(const valarray_t& w, valarray_t& gradient, double& error) = 0;
  private:
    valarray_t projection(const valarray_t& w, double z) const;
    double findTheta(const valarray_t& v, double z) const;
  };

  struct ValarrayUtil
  {
    typedef std::valarray<double> valarray_t;
    static double dot(const valarray_t& l, const valarray_t& r);
    static double dot(const InstanceData& l, const valarray_t& r);
  };

  struct LogLoss : public ValarrayUtil
  {
    /** @return loss for this sample */
    static double addGradient(const valarray_t& w, const valarray_t& x, double y, valarray_t& gradient);
    static double addGradient(const valarray_t& w, const InstanceData&, valarray_t& gradient);
  };

  struct HingeLoss : public ValarrayUtil
  {
    static double addGradient(const valarray_t& w, const InstanceData&, valarray_t& gradient);
  };
  struct ExpLoss : public ValarrayUtil
  {
    static double addGradient(const valarray_t& w, const InstanceData&, valarray_t& gradient);
  };
  struct SigmoidLoss : public ValarrayUtil
  {
    static double addGradient(const valarray_t& w, const InstanceData&, valarray_t& gradient);
  };

}

#endif /* _L1BALL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
