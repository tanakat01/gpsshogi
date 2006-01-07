/* siblingUtilGenerator.h
 */
#ifndef _SIBLINGUTILGENERATOR_H
#define _SIBLINGUTILGENERATOR_H

#include "osl/ppair/instanceGenerator.h"
#include "osl/ppair/siblingPolicy.h"
#include "osl/move.h"
#include <vector>
namespace osl
{
  namespace stat
  {
    class ActivityCount;
  }
  namespace ppair
  {
    /**
     * 少し昔の直後の取り返ししか考えないバージョン
     */
    class SiblingUtilGenerator : public InstanceGenerator
    {
      const stat::ActivityCount& activities;
      SiblingPolicy policy;
    public:
      SiblingUtilGenerator(const stat::ActivityCount& a, SiblingPolicy p);
      ~SiblingUtilGenerator();
      void generate(size_t matchID,
		    NumEffectState& initial, size_t positionID, 
		    const osl::vector<Move>& moves,
		    DiscriminationInstanceArray& data);

    };
  } // namespace ppair
} // namespace osl

#endif /* _SIBLINGUTILGENERATOR_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
