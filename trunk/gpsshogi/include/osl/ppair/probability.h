/* probability.h
 */
#ifndef _PROBABILITY_H
#define _PROBABILITY_H

#include <algorithm>
#include <cmath>
#include <iosfwd>
namespace osl
{
  namespace ppair
  {

    /**
     * PiecePairEvalTable の評価関数用の統計情報
     */
    struct Probability
    {
      static double upper_limit;
      static double unknown_shape_value;
      static const unsigned int stabilizer = 100u;

      unsigned int numerator, denominator;
      explicit Probability(unsigned int n=0, unsigned int d=0)
	: numerator(n), denominator(d)
      {
      }
      double probability() const
      {
	return std::max(0.0,static_cast<double>(numerator)-stabilizer)
	  / (std::max(stabilizer,denominator));
      }
      double minusLogProbability() const
      {
	return -log(probability())/log(2.0);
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

#endif /* _PROBABILITY_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
