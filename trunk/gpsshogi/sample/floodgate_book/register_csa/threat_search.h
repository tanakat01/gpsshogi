#ifndef _REGISTER_CSA_THREAT_SEARCH_H
#define _REGISTER_CSA_THREAT_SEARCH_H

#include <osl/basic_type.h>
#include <boost/optional.hpp>
#include <vector>

namespace rc
{
  class ThreatSearch
  {
    /**
     * Skip the first ignore_initial_moves moves since it is very less
     * likely that there are threats in the initial part of games.
     */
    int ignore_initial_moves;
  public:
    explicit ThreatSearch(int ignore_initial_moves_ = 70);
    void setup();
    /**
     * Search for threat-escaping-threat (Tsumero-nogre-no-tsumero in
     * Japanese) in moves of a game and returns n-th moves,
     * starting with 1.
     */
    std::vector<int> search(const std::vector<osl::Move>& moves);
  };

}

#endif /* _REGISTER_CSA_THREAT_SEARCH_H */
