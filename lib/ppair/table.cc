/* table.cc
 */
#include "osl/ppair/table.h"
#include <iostream>

namespace osl
{
  namespace ppair
  {
    Table::Table() 
      : blackProbabilities(new Probability[PiecePairEvalTable::maxPairIndex]),
	whiteProbabilities(new Probability[PiecePairEvalTable::maxPairIndex])
    {
    }
    Table::~Table()
    {
    }
    std::pair<double,double> Table::makeSymmetric()
    {
      double minProbability = 1.0;
      double maxProbability = 0;
      for (unsigned int i=0; i<PiecePairEvalTable::maxPieceIndex; ++i)
      {
	for (unsigned int j=i+1; j<PiecePairEvalTable::maxPieceIndex; ++j)
	{
	  const unsigned int index1 = indexOf(i,j);
	  const unsigned int index2 = indexOf(j,i);
	  const double probb = 
	    makeSymmetricOf(blackProbabilities[index1], 
			    blackProbabilities[index2]);
	  const double probw = 
	    makeSymmetricOf(whiteProbabilities[index1], 
			    whiteProbabilities[index2]);

	  if (probb)
	    minProbability = std::min(probb, minProbability);
	  if (probw)
	    minProbability = std::min(probw, minProbability);
	  maxProbability = std::max(maxProbability, 
				    std::max(probb, probw));
	}
      }
      return std::make_pair(minProbability,maxProbability);
    }
    
    void Table::printAll(std::ostream& os)
    {
      for (size_t i=0; i<PiecePairEvalTable::maxPairIndex; ++i)
      {
	const Probability& p = blackProbabilities[i];
	p.printIfNonZero(i,os);
      }
      for (size_t i=0; i<PiecePairEvalTable::maxPairIndex; ++i)
      {
	const Probability& p = whiteProbabilities[i];
	p.printIfNonZero(i,os);
      }
    }
    void Table::binaryDump(std::ostream& os) const
    {
      os.write(reinterpret_cast<const char*>(&blackProbabilities[0]), 
	       sizeof(Probability)*PiecePairEvalTable::maxPairIndex);
      os.write(reinterpret_cast<const char*>(&whiteProbabilities[0]), 
	       sizeof(Probability)*PiecePairEvalTable::maxPairIndex);
    }
    
    void Table::binaryLoad(std::istream& is)
    {
      is.read(reinterpret_cast<char*>(&blackProbabilities[0]), 
	      sizeof(Probability)*PiecePairEvalTable::maxPairIndex);
      is.read(reinterpret_cast<char*>(&whiteProbabilities[0]), 
	      sizeof(Probability)*PiecePairEvalTable::maxPairIndex);
    }
    
  } // namespace ppair
} // namespace osl


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
