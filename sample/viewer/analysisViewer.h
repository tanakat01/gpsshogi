#ifndef _ANALYSIS_VIEWER_H
#define _ANALYSIS_VIEWER_H
#include "boardAndListTabChild.h"
#include "osl/state/simpleState.h"
#include "osl/state/hashEffectState.h"
#include "osl/search/simpleHashTable.h"
#include "osl/game_playing/gameState.h"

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
class SearchMoveTree;
class SearchMoveTreeItem;

class AnalysisViewer : public BoardAndListTabChild
{
public:
  AnalysisViewer(QWidget *parent = 0, const char *name = 0);
  ~AnalysisViewer();
  virtual QSize sizeHint() const;
  bool analyze(const osl::state::SimpleState& s,
	       const osl::stl::vector<osl::Move>& moves);
private:
  bool analyze(const osl::game_playing::GameState& s);
  void bestMoves(const osl::search::SimpleHashRecord *record);
  int getLeafValue(const osl::search::SimpleHashRecord *r,
		   const osl::state::SimpleState& s);
  void addItem(const osl::search::SimpleHashRecord *record);

  QListView *moveList;
  osl::game_playing::SearchPlayer *player;
};

#endif // _ANALYSIS_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
