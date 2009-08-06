/* probability.h
 */
#ifndef _PPAIR_PROBABILITY_H
#define _PPAIR_PROBABILITY_H

#include "osl/stat/probability.h"
#include <iosfwd>
namespace osl
{
  namespace ppair
  {

    /**
     * PiecePairEvalTable の評価関数用の統計情報
     */
    struct Probability : public stat::Probability
    {
      static double upper_limit;
      static double unknown_shape_value;
      static const unsigned int stabilizer = 100u;
      typedef stat::Probability base_t;
      explicit Probability(unsigned int n=0, unsigned int d=0)
	: base_t(n,d)
      {
      }
      double probability() const
      {
	return base_t::probability(stabilizer);
      }
      /** 悪形の(指されなかった)確率 */
      double badShapeProbability() const
      {
	return 1.0-probability();
      }
      /**
       * ありそうな手ほど高い点を返す
       * 悪い形を元にしたバージョン
       * 多分 obsolete
       */
      double scaledLogProbability(double scale, double bias) const
      {
	if (denominator < 10)
	  return unknown_shape_value;
	if (! badShapeProbability())
	  return 0.0;
	return std::min(upper_limit,
			-log(badShapeProbability())*scale + bias);
      }
      /** 1行にテキスト出力 */
      void printIfNonZero(int i, std::ostream& os) const;
    };

  } // namespace ppair
} // namespace osl

#endif /* _PPAIR_PROBABILITY_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
