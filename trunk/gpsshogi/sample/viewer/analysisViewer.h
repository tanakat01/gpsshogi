#ifndef _ANALYSIS_VIEWER_H
#define _ANALYSIS_VIEWER_H
#include "boardAndListTabChild.h"
#include "osl/state/simpleState.h"
#include "osl/state/hashEffectState.h"
#include "osl/search/simpleHashTable.h"
#include "osl/game_playing/gameState.h"

#include <boost/scoped_ptr.hpp>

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
class SearchDialogImpl;

class AnalysisViewer : public BoardAndListTabChild
{
public:
  AnalysisViewer(QWidget *parent = 0, const char *name = 0);
  virtual QSize sizeHint() const;
  bool analyze(const osl::state::SimpleState& s,
	       const osl::stl::vector<osl::Move>& moves);
  const osl::search::SimpleHashRecord *selectedRecord();
private:
  bool analyze(const osl::game_playing::GameState& s);
  void bestMoves(const osl::search::SimpleHashRecord *record);
  int getLeafValue(const osl::search::SimpleHashRecord *r,
		   const osl::state::SimpleState& s);
  void addItem(const osl::search::SimpleHashRecord *record);
  void saveSearchValue(const SearchDialogImpl& dialog);

  QListView *moveList;
  boost::scoped_ptr<osl::game_playing::SearchPlayer> player;

  int algorithmIndex;
  int depthLimit;
  int initialDepthLimit;
  int deepningStep;
  int nodeLimit;
  int tableSizeLimit;
  int tableRecordLimit;
  int searchTime;

  static const QString COMPOSITE_MTDF;
  static const QString PAIR_MTDF;
  static const QString PLAIN_MTDF;
  static const QString COMPOSITE_ALPHA_BETA;
  static const QString PAIR_ALPHA_BETA;
  static const QString PLAIN_ALPHA_BETA;
};
#endif // _ANALYSIS_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
