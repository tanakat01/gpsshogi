#ifndef _CHECKMATE_VIEWER_H
#define _CHECKMATE_VIEWER_H
#include "boardAndListTabChild.h"
#include "moveTree.h"

#include "osl/state/hashEffectState.h"
#include "osl/checkmate/dualCheckmateSearcher.h"

#include <boost/scoped_ptr.hpp>

class CheckMoveItem;
class MoveCountTip;

class CheckMoveViewer : public MoveTree
{
  Q_OBJECT
public:
  CheckMoveViewer(QWidget *parent = 0, const char *name = 0);
  ~CheckMoveViewer();
  bool analyze(const osl::state::SimpleState &state, int node_limit,
	       bool change_turn);
private slots:
  void showRecord();
protected:
  void showContextMenu(Q3PopupMenu *);
private:
  enum check_state
  {
    CHECKMATE = 0,
    NO_CHECKMATE,
    NO_CHECKMATE_LOOP,
    UNKNOWN
  };

  void addItemAttack(CheckMoveItem *parent, const osl::CheckHashRecord *record);
  void addItemDefense(CheckMoveItem *parent, const osl::CheckHashRecord *record);
  check_state analyze(const osl::state::SimpleState &state, int table_size,
		      int node_limit, bool change_turn);

  typedef osl::checkmate::DualCheckmateSearcher<osl::checkmate::DominanceTable> searcher_t;
  boost::scoped_ptr<searcher_t> searcher;
#if QT_VERSION <= 0x040000
  MoveCountTip *tip;
#endif
};

class CheckmateViewer : public BoardAndListTabChild
{
public:
  CheckmateViewer(QWidget *parent = 0, const char *name = 0);
  bool analyze(const osl::state::SimpleState &state, int node_limit,
	       bool change_turn=false);
};
#endif // _CHECKMATE_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
