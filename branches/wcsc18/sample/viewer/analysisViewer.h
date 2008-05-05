#ifndef _ANALYSIS_VIEWER_H
#define _ANALYSIS_VIEWER_H
#include "boardAndListTabChild.h"
#include "moveTree.h"

#include "osl/state/simpleState.h"
#include "osl/state/hashEffectState.h"
#include "osl/search/simpleHashTable.h"
#include "osl/game_playing/gameState.h"
#include "osl/game_playing/searchPlayer.h"

#include <boost/scoped_ptr.hpp>

namespace osl
{
  namespace search
  {
    class SimpleHashRecord;
    namespace analyzer
    {
      class RecordSet;
    } // namespace analyzer
  }
}

class Q3ListView;
class Q3ListViewItem;
class SearchMoveTree;
class SearchMoveTreeItem;
class SearchDialogImpl;
#if QT_VERSION < 0x040000
#define Q3PopupMenu QPopupMenu
#endif
class Q3PopupMenu;

class AnalysisViewer : public BoardAndListTabChild
{
Q_OBJECT
public:
  AnalysisViewer(QWidget *parent = 0, const char *name = 0);
  virtual QSize sizeHint() const;
  bool analyze(const osl::state::SimpleState& s,
	       const osl::stl::vector<osl::Move>& moves);
  bool analyzeWithSavedValue(const osl::state::SimpleState& s,
			     const osl::stl::vector<osl::Move>& moves);
  const osl::search::SimpleHashRecord *selectedRecord();
  const osl::search::SimpleHashRecord *getRecord() {
    return record;
  }
  int getLimit();
public slots:
  QWidget *moveGenerateDialog();
private slots:
#if QT_VERSION >= 0x040000
  void openMoves(Q3ListViewItem *item);
#else
  void openMoves(QListViewItem *item);
#endif
private:
  void bestMoves(const osl::HashEffectState&, 
		 bool, const osl::search::SimpleHashTable&,
		 const osl::search::SimpleHashRecord *record);
  int getRecordValue(const osl::search::SimpleHashRecord *r,
		     osl::Player turn);
  void getBestMoves(const osl::search::SimpleHashRecord *r,
		    osl::search::analyzer::RecordSet& dejavu,
		    int value, bool is_lower, QString& current);
  void saveSearchValue(const SearchDialogImpl& dialog);

  Q3ListView *moveList;
  boost::scoped_ptr<osl::game_playing::SearchPlayer> player;
  const osl::search::SimpleHashRecord *record;

  QString algorithm;
  int algorithmIndex;
  int depthLimit;
  int initialDepthLimit;
  int deepningStep;
  int nodeLimit;
  int tableSizeLimit;
  int tableRecordLimit;
  int checkmateNodeLimit;
  int searchTime;

  static const QString EACH_PROGRESS_MTDF;
  static const QString PROGRESS_MTDF;
  static const QString PLAIN_MTDF;
  static const QString EACH_PROGRESS_ALPHA_BETA;
  static const QString PROGRESS_ALPHA_BETA;
  static const QString PLAIN_ALPHA_BETA;
};

class SearchMoveTree : public MoveTree
{
  Q_OBJECT
public:
  SearchMoveTree(QWidget *parent = 0, const char *name = 0);
  void addRecord(const osl::state::SimpleState& state,
		 const osl::search::SimpleHashTable *table,
		 const osl::search::SimpleHashRecord *record,
		 const osl::game_playing::SearchPlayer *player);
  const osl::state::SimpleState initialState() const { return initial_state; }
  const osl::search::SimpleHashTable& getTable() const { return *table; }
  void setNeedGeneration() { need_move_generation = true; }
  bool needGeneration() const { return need_move_generation; }
protected:
  void showContextMenu(Q3PopupMenu *);
private slots:
  void showQuiescenceRecord();
  void showSubtree();
  void showRecord();
  void showHistoryMoves();
private:
  void addItem(const osl::search::SimpleHashRecord *record);

  osl::state::SimpleState initial_state;
  const osl::search::SimpleHashTable *table;
  const osl::game_playing::SearchPlayer *player;
  bool need_move_generation;
};
#endif // _ANALYSIS_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
