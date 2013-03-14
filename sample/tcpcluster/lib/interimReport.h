/* interimReport.h
 */
#ifndef GPSSHOGI_INTERIMREPORT_H
#define GPSSHOGI_INTERIMREPORT_H

#include "osl/misc/cstdint.h"
#include "osl/player.h"
#include <string>
#include <vector>
namespace gpsshogi
{
  struct InterimReport
  {
    int owner;
    std::vector<std::string> pv;
    std::string last_string, result_line;
    /** sign of best_value: relative in UsiSlave, fixed in SearchNode */
    volatile int best_value, depth_of_bestmove, depth_head;
    volatile uint64_t node_count;
    volatile double elapsed;
    volatile bool stopped, aborted, last_message_ignored;

    explicit InterimReport(int owner=-1);
    ~InterimReport();
    /** @return importance on search tree */
    bool updateByInfo(const std::string& line, int id);
    void finished(const std::string& line);

    std::string composeInfo(bool negate_score=false) const;
    std::string joinPV() const;
    std::string makeSearchResult() const;

    void set(osl::Player turn, const InterimReport&);
    bool finishedNormally() const 
    {
      return ! stopped && ! aborted;
    }
    int bestValue() const { return best_value; }
  };
}


#endif /* GPSSHOGI_INTERIMREPORT_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
