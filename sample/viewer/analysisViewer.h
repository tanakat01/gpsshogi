#ifndef _ANALYSIS_VIEWER_H
#define _ANALYSIS_VIEWER_H
#include "tabchild.h"
#include "osl/state/simpleState.h"
#include "osl/state/hashEffectState.h"
#include "osl/search/simpleHashTable.h"

namespace gpsshogi
{
  namespace gui
  {
    class Board;
  }
}

class QListView;

class AnalysisViewer : public TabChild
{
public:
  AnalysisViewer(QWidget *parent = 0, const char *name = 0);
  virtual QSize sizeHint() const;
  void analyze(const osl::state::SimpleState& s);
  // FIXME dummies
  void forward() {}
  void backward() {}
  void toInitialState() {}
  int moveCount() const {return 0;}
  osl::Player turn() const { return osl::BLACK; }
private:
  void bestMoves(osl::search::SimpleHashTable& table,
		 osl::state::HashEffectState& hState);
  int getLeafValue(osl::search::SimpleHashTable& table,
		   osl::state::HashEffectState& hState);

  gpsshogi::gui::Board *board;
  QListView *moveList;
  QListView *bestList;
  osl::state::SimpleState state;

  int tableSize;
  int hashLimit;
  int searchLimit;
};

#endif // _ANALYSIS_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
