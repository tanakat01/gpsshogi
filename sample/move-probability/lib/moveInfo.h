/* moveInfo.h
 */
#ifndef GPSSHOGI_MOVEINFO_H
#define GPSSHOGI_MOVEINFO_H

#include "stateInfo.h"

namespace gpsshogi
{
  struct MoveInfo
  {
    Move move;
    int see, plain_see;
    bool check, open_check;
    Player player;
    MoveInfo(const StateInfo&, Move);

    bool adhocAdjustSlider(const StateInfo&) const;
    bool adhocAdjustBishopFork(const StateInfo&) const;
    bool adhocAdjustBreakThreatmate(const StateInfo&) const;
    bool adhocAdjustAttackCheckmateDefender(const StateInfo&) const;
    bool adhocAdjustKeepCheckmateDefender(const StateInfo&) const;
  };
}


#endif /* GPSSHOGI_MOVEINFO_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
