#ifndef _CHECKMATE_VIEWER_H
#define _CHECKMATE_VIEWER_H
#include "tabchild.h"
#include <qlistview.h>

#include "osl/state/hashEffectState.h"
#include "osl/checkmate/dualCheckmateSearcher.h"

namespace gpsshogi
{
  namespace gui
  {
    class Board;
  }
}

class CheckMoveItem;
class MoveCountTip;

class CheckMoveViewer : public QListView
{
public:
  CheckMoveViewer(QWidget *parent = 0, const char *name = 0);
  ~CheckMoveViewer();
  bool analyze(const osl::state::SimpleState &state);
private:
  void addItem(CheckMoveItem *parent, const osl::CheckHashRecord *record);
  typedef osl::checkmate::DualCheckmateSearcher<osl::state::HashEffectState, osl::checkmate::DominanceTable, osl::checkmate::LibertyEstimator,osl::checkmate::PieceCost> searcher_t;
  searcher_t *searcher;
  MoveCountTip *tip;
};

class CheckmateViewer : public TabChild
{
Q_OBJECT
public:
  CheckmateViewer(QWidget *parent = 0, const char *name = 0);
  bool analyze(const osl::state::SimpleState &state);
  const osl::state::SimpleState& getState() const;
  void toggleOrientation();
  // FIXME dummies
  void forward() {}
  void backward() {}
  void toInitialState() {}
  int moveCount() const {return 0;}
  osl::Player turn() const { return osl::BLACK; }
private slots:
  void updateBoard(QListViewItem *i);
private:
  gpsshogi::gui::Board *board;
  osl::state::SimpleState initialState;
  CheckMoveViewer *moveViewer;
  int numMoves;
};
#endif // _CHECKMATE_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
