/* probability.cc
 */
#include "osl/ppair/probability.h"
#include "osl/eval/ppair/piecePairEval.h"
#include "osl/eval/ppair/piecePairIndex.h"
#include <iostream>

namespace osl
{
  using namespace eval;
  namespace ppair
  {
    const unsigned int Probability::stabilizer;
    double Probability::upper_limit = 40.0;
    double Probability::unknown_shape_value = 0.0;
    void Probability::printIfNonZero(int i, std::ostream& os) const
    {
      if (! denominator)
	return;
      if ((denominator > 10) && (numerator == denominator))
      {
	size_t i1, i2;
	PiecePairIndex::meltIndex(i,i1,i2);
	// std::cerr << i << "\t" << i1 << "\t" << i2 << "\t";
	std::cerr << numerator << "\t" << denominator << "\t";
	PtypeO ptypeo;
	Position pos;
	PiecePairIndex::meltIndex(i1,pos,ptypeo);
	std::cerr << ptypeo << " " << pos << "\t";
	PiecePairIndex::meltIndex(i2,pos,ptypeo);
	std::cerr << ptypeo << " " << pos << "\n";
      }
      os << i << "\t" << numerator << "\t" << denominator << "\t"
	 << -log((double)(denominator-numerator)/denominator)/log(2.0)*100.0 << "\t"
	 << (double)numerator/denominator << "\n";
    }
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
