/* siblingUtilGenerator.cc
 */
#include "osl/ppair/siblingUtilGenerator.h"
#include "osl/ppair/siblingUtil.h"

osl::ppair::SiblingUtilGenerator::
SiblingUtilGenerator(const stat::ActivityCount& a, SiblingPolicy p)
    : activities(a), policy(p)
{
}

osl::ppair::SiblingUtilGenerator::
~SiblingUtilGenerator()
{
}

void osl::ppair::SiblingUtilGenerator::
generate(size_t matchID, NumEffectState& initial, size_t positionID, 
	 const osl::vector<Move>& moves,
	 DiscriminationInstanceArray& data)
{
    SiblingUtil::generateInstances(initial, moves, activities, policy, data);
}

/* ------------------------------------------------------------------------- */
