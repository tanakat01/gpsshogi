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

namespace osl
{
  namespace search
  {
    class SimpleHashRecord;
  }
  namespace game_playing
  {
    class SearchPlayer;
  }
}

class QListView;
class QListViewItem;
class MoveTree;
class MoveTreeItem;

class AnalysisViewer : public TabChild
{
Q_OBJECT
public:
  AnalysisViewer(QWidget *parent = 0, const char *name = 0);
  ~AnalysisViewer();
  virtual QSize sizeHint() const;
  bool analyze(const osl::state::SimpleState& s);
  void toInitialState();
  osl::Player turn() const;
  void forward();
  void backward();
  int moveCount() const;
  const osl::state::SimpleState& getState() const;
  void toggleOrientation();
signals:
  void statusChanged();
private slots:
  void updateBoard(MoveTreeItem *item);
private:
  void bestMoves(const osl::search::SimpleHashRecord *record,
		 const osl::state::SimpleState& state);
  int getLeafValue(const osl::search::SimpleHashRecord *r,
		   const osl::state::SimpleState& s);
  void addItem(const osl::search::SimpleHashRecord *record);

  int numMoves;
  gpsshogi::gui::Board *board;
  QListView *moveList;
  MoveTree *moveTree;
  osl::state::SimpleState state;
  osl::game_playing::SearchPlayer *player;
};

#endif // _ANALYSIS_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
