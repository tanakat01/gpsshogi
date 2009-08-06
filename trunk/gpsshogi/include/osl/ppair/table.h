/* table.h
 */
#ifndef _TABLE_H
#define _TABLE_H

#include "osl/ppair/probability.h"
#include "osl/eval/ppair/piecePairEval.h"
#include <utility>
#include <boost/scoped_array.hpp>
namespace osl
{
  namespace ppair
  {
    using namespace osl::eval;
    /**
     * PiecePairEvalTable の評価関数用の統計情報
     * 先手後手それぞれの立場から見た，ペアの生成確率の表
     */
    struct Table
    {
      typedef boost::scoped_array<Probability> array_t;
      array_t blackProbabilities;
      array_t whiteProbabilities;
      Table();
      ~Table();
      void adjustProbability(Probability& prob, bool supported)
      {
	prob.denominator += 1;
	if (supported)
	  prob.numerator += 1;
      }
      static unsigned int indexOf(unsigned int i1, unsigned int i2)
      {
	return PiecePairIndex::indexOf(i1, i2);
      }
      /**
       * index1 と index2 の順番には無頓着。あとで makeSymmetric で調整する
       */
      void adjustRelation(Player P, unsigned int index1, unsigned int index2,
			  bool supported)
      {
	array_t& array = (P == BLACK) ? blackProbabilities : whiteProbabilities;
	adjustProbability(array[indexOf(index1, index2)], supported);
      }
      /**
       * valueOf(i1,i2) と valueOf(i2,i1) が同じになるように調整する
       * @return <最小値,最大値>
       */
      std::pair<double,double> makeSymmetric();
      double makeSymmetricOf(Probability& p1, Probability& p2)
      {
	const unsigned int numerator = p1.numerator + p2.numerator;
	const unsigned int denominator = p1.denominator + p2.denominator;
    
	p1 = Probability(numerator, denominator);
	p2 = Probability(numerator, denominator);
	return p1.badShapeProbability();
      }
      double logValue(unsigned int i1, unsigned int i2, double scale, double bias)
      {
	const unsigned int index = indexOf(i1, i2);
	return blackProbabilities[index].scaledLogProbability(scale,bias)
	  - whiteProbabilities[index].scaledLogProbability(scale,bias);
      }
      void printAll(std::ostream& os);

      /** bug: endian unsafe */
      void binaryDump(std::ostream& os) const;
      /** bug: endian unsafe */
      void binaryLoad(std::istream& is);

      const Probability& probability(Player P, unsigned int i1, unsigned int i2) const
      {
	if (P == BLACK)
	  return blackProbabilities[indexOf(i1,i2)];
	else
	  return whiteProbabilities[indexOf(i1,i2)];
      }
      size_t occurrence(unsigned int index) const
      {
	// 生成確率テーブルが前提
	return blackProbabilities[index].denominator
	  + whiteProbabilities[index].denominator;
      }
    };
  }
}

#endif /* _TABLE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
