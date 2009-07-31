/* rootAnalyzer.h
 */
#ifndef GPSSHOGI_ROOTANALYZER_H
#define GPSSHOGI_ROOTANALYZER_H

#include "osl/state/numEffectState.h"
#include "osl/stl/vector.h"
#include <string>

bool match(const osl::NumEffectState& src, const osl::vector<osl::Move>& moves,
	   int last_move,
	   std::string& japanese_euc, std::string& english);


#endif /* GPSSHOGI_ROOTANALYZER_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
