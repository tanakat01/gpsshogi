#ifndef _CHECKMATE_VIEWER_H
#define _CHECKMATE_VIEWER_H
#include <qlistview.h>

#include "osl/state/hashEffectState.h"
#include "osl/checkmate/dualCheckmateSearcher.h"

class CheckMoveItem;
class MoveCountTip;

class CheckmateViewer : public QListView
{
public:
  CheckmateViewer(QWidget *parent = 0, const char *name = 0);
  ~CheckmateViewer();
  void analyze(const osl::state::SimpleState &state);
private:
  void addItem(CheckMoveItem *parent, const osl::CheckHashRecord *record);
  typedef osl::checkmate::DualCheckmateSearcher<osl::state::HashEffectState, osl::checkmate::DominanceTable, osl::checkmate::LibertyEstimator,osl::checkmate::PieceCost> searcher_t;
  searcher_t *searcher;
  MoveCountTip *tip;
};
#endif // _CHECKMATE_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
