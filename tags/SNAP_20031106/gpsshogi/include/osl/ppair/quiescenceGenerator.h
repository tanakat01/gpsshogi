/* quiescenceGenerator.h
 */
#ifndef _QUIESCENCEGENERATOR_H
#define _QUIESCENCEGENERATOR_H

#include "osl/ppair/instanceGenerator.h"
#include "osl/ppair/siblingPolicy.h"
#include "osl/ppair/activity.h"
#include <boost/scoped_array.hpp>
namespace osl
{
  namespace ppair
  {
    class CaptureAnnotations;
    struct QuiescenceGenerator : public InstanceGenerator
    {
      Activity activities;
      boost::scoped_array<CaptureAnnotations> annotations;
      SiblingPolicy policy;
      bool ignoreHotMove, useProgress;
    public:
      QuiescenceGenerator(const Activity& a, SiblingPolicy policy,
			  size_t numMatches, const char *annotation,
			  bool ignoreHotMove, bool useProgress);
      ~QuiescenceGenerator();
      void generate(size_t matchID,
		    NumEffectState& initial, size_t positionID, 
		    const std::vector<Move>& moves,
		    DiscriminationInstanceArray& out);
      
    };
  } // namespace ppair
}

#endif /* _QUIESCENCEGENERATOR_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
