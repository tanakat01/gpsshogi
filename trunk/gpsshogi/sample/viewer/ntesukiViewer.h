#ifndef _NTESUKI_VIEWER_H
#define _NTESUKI_VIEWER_H
#include "tabchild.h"
#include <qlistview.h>

#include "osl/state/hashEffectState.h"
#include "osl/ntesuki/pdNtesukiTable.h"
#include "osl/ntesuki/dfpnNtesuki.h"
#include "osl/ntesuki/ntesukiMoveGenerator.h"
#include "osl/state/hashEffectState.h"

namespace gpsshogi
{
  namespace gui
  {
    class Board;
  }
}

class NtesukiMoveItem;

class NtesukiMoveViewer : public QListView
{
Q_OBJECT
public:
  NtesukiMoveViewer(QWidget *parent = 0, const char *name = 0);
  ~NtesukiMoveViewer();
  bool analyze(const osl::state::SimpleState &state);
private:
  typedef osl::HashEffectState state_t;
  typedef osl::ntesuki::GetAttackMoves attack_move_t;
  typedef osl::ntesuki::GetRichDefenseMoves defense_move_t;
  typedef osl::ntesuki::DfpnNtesukiSearcher<state_t, attack_move_t, defense_move_t> searcher_t;

  void addItem(NtesukiMoveItem *parent,
	       const osl::ntesuki::PdNtesukiTable& table,
	       osl::hash::HashKey key,
	       const osl::MoveVector moves_to_here);
};

class NtesukiViewer : public TabChild
{
Q_OBJECT
  osl::state::SimpleState initialState;
public:
  NtesukiViewer(QWidget *parent = 0, const char *name = 0);
  bool analyze(const osl::state::SimpleState &state);
  void toInitialState();
  const osl::state::SimpleState& getState() const;
  void toggleOrientation();
  // FIXME dummies
  void forward() {}
  void backward() {}
  int moveCount() const {return 0;}
  osl::Player turn() const { return osl::BLACK; }
private:
  gpsshogi::gui::Board *board;
  NtesukiMoveViewer *moveViewer;
public slots:
  void setStateFromListItem(QListViewItem* item);
};
#endif // _NTESUKI_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
