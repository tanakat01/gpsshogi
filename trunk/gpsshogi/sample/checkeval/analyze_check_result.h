/* analyze_check_result.h
 */
#ifndef _ANALYZE_CHECK_RESULT_H
#define _ANALYZE_CHECK_RESULT_H

#include "osl/checkmate/analyzer/checkTableAnalyzer.h"
#include "osl/checkmate/checkHashRecord.h"
#include <iostream>
#include <iomanip>
namespace osl
{
  namespace checkmate
  {
    enum ResultType { PROOF=0, DISPROOF=1, UNKNOWN=2, INVALID=3 };
    void output_property(ResultType result, int tree_size, 
			 int proof, int disproof, std::ostream& os) 
    {
      os << std::setw(4) << result 
	 << " "  << std::setw(4) << tree_size 
	 << " "  << std::setw(4) << proof 
	 << " "  << std::setw(4) << disproof
	 << "  ";
    }
    void output_invalid(std::ostream& os) 
    {
      output_property(INVALID, 0, 0, 0, os);
    }
    void analyze_check_result(bool is_checkmate, const CheckHashRecord *record,
			      bool attack_turn, const PathEncoding& path,
			      std::ostream& os)
    {
      CheckTableAnalyzer analyzer;
      if (is_checkmate)
      {
	size_t leaf_size, fake_disproof;
	const size_t tree_size = 
	  analyzer.proofTreeSize(record,path,attack_turn, leaf_size, fake_disproof);
	output_property(PROOF, tree_size, leaf_size, fake_disproof, os);
      }
      else
      {
	if (isCheckmateFail(record->proofDisProof) || record->findLoop(path))
	{
	  size_t leaf_size, fake_proof;
	  const size_t tree_size =	
	    analyzer.disproofTreeSize(record,path,!attack_turn,leaf_size, fake_proof);
	  output_property(DISPROOF, tree_size, 
			  fake_proof, leaf_size, os);
	}
	else
	{
	  const size_t tree_size = analyzer.treeSize(record);
	  output_property(UNKNOWN, tree_size, 
			  getProof(record->proofDisProof), 
			  getDisProof(record->proofDisProof), os);
	}
      }
    }
  } // namespace checkmate
} // namespace osl

#endif /* _ANALYZE_CHECK_RESULT_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
