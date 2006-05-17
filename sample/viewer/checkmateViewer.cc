#include "checkmateViewer.h"
#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"
#include "osl/checkmate/analyzer/proofTreeDepth.h"
#include "osl/effect_util/effectUtil.h"
#include "osl/apply_move/applyMove.h"

#include <qmessagebox.h>
#include <qtooltip.h>
#include <qlayout.h>
#if QT_VERSION >= 0x040000
# include <Q3PopupMenu>
# include <Q3Action>
#else
# include <qpopupmenu.h>
# include <qaction.h>
# define Q3PopupMenu QPopupMenu
# define Q3Action QAction
#endif
#include <sstream>

static const bool show_side_nodes = false;

using gpsshogi::gui::Util;

namespace
{
  template <class Parent>
  void addItemAttack(Parent *parent,
		     const osl::CheckHashRecord *record)
  {
    assert(parent);
    if (! record)
      return;
    const osl::checkmate::CheckMove *best_move = record->bestMove;
    if (best_move)
    {
      osl::checkmate::analyzer::ProofTreeDepth depth_analyzer;
      int solution_depth = record->proofDisproof().isCheckmateSuccess() ? 1 : -1;
      if (best_move->record
 	  && best_move->record->proofDisproof().isCheckmateSuccess())
	solution_depth = depth_analyzer.depth(best_move->record, false) + 1;
      new CheckMoveItem(parent, best_move->move, solution_depth, record, true);
    }
    if (! show_side_nodes)
      return;
    for (osl::checkmate::CheckMoveList::const_iterator i = record->moves.begin();
	 i != record->moves.end(); i++)
    {
      if (best_move && i->move == best_move->move)
	continue;
      osl::checkmate::analyzer::ProofTreeDepth depth_analyzer;
      int solution_depth = -1;
      if (i->record && i->record->proofDisproof().isCheckmateSuccess())
	solution_depth = depth_analyzer.depth(i->record, false) + 1;
      new CheckMoveItem(parent, i->move, solution_depth, record, true);
    }
  }

  template <class Parent>
  void addItemDefense(Parent *parent,
		      const osl::CheckHashRecord *record)
  {
    assert(parent);
    if (! record)
      return;

    for (osl::checkmate::CheckMoveList::const_iterator i = record->moves.begin();
	 i != record->moves.end(); i++)
    {
      osl::checkmate::analyzer::ProofTreeDepth depth_analyzer;
      int solution_depth = record->proofDisproof().isCheckmateSuccess()
	? 0 : -1;
      if (i->record && i->record->proofDisproof().isCheckmateSuccess())
	solution_depth = depth_analyzer.depth(i->record, true) + 1;
      new CheckMoveItem(parent, i->move, solution_depth, record, false);
    }
  }
}

class CheckMoveItem : public MoveTreeItem
{
public:
  CheckMoveItem(MoveTree *parent, osl::Move move, int moves, 
		const osl::CheckHashRecord *r, bool attack) :
    MoveTreeItem(parent, move, move.isPass() ? "PASS" : Util::moveToString(move)),
    numMoves(moves), parent_record(r), record(0), is_attack(attack) {
    setRecord();
  }
  CheckMoveItem(MoveTreeItem *parent, osl::Move move, int moves,
		const osl::CheckHashRecord *r, bool attack) :
    MoveTreeItem(parent, move, move.isPass() ? "PASS" : Util::moveToString(move)),
    numMoves(moves), parent_record(r), record(0), is_attack(attack) {
    setRecord();
  }
  bool isBestMove() const {
    return numMoves >= 0;
  }
  int getNumMoves() const {
    return numMoves;
  }
  int compare(Q3ListViewItem *i, int col, bool ascending) const {
    CheckMoveItem *item = (CheckMoveItem *)i;
    if (numMoves < item->getNumMoves())
      return 1;
    else if (numMoves > item->getNumMoves())
      return -1;

    return MoveTreeItem::compare(i, col, ascending);
  }
  void setOpen(bool);
  void paintCell(QPainter *p, const QColorGroup &cg,
		 int column, int width, int align);

  const osl::CheckHashRecord *getRecord() const { return record; }
  const osl::CheckHashRecord *getParent() const { return parent_record; }
  bool isAttack() const { return is_attack; }

  static const osl::CheckHashRecord* next(const osl::CheckHashRecord *record,
					  osl::Move move)
  {
    if (! record)
      return 0;
    if (record->finalByDominance())
      record = record->finalByDominance();
    const osl::checkmate::CheckMove *check_move = record->moves.find(move);
    return check_move ? check_move->record : 0;
  }
  static const QString proofString(const osl::CheckHashRecord *record)
  {
    if (!record)
      return QString("N/A");
    const int proof = record->proofDisproof().proof();
    if (proof > osl::ProofDisproof::PROOF_LIMIT)
      return QString("INF");
    return QString::number(proof);
  }
  static const QString disproofString(const osl::CheckHashRecord *record)
  {
    if (!record)
      return QString("N/A");
    const int disproof = record->proofDisproof().disproof();
    if (disproof > osl::ProofDisproof::DISPROOF_LIMIT)
      return QString("INF");
    return QString::number(disproof);
  }
private:
  void setRecord()
  {
    if (! parent_record)
      return;
    if (parent_record->bestMove && parent_record->bestMove->move == getMove())
      record = parent_record->bestMove->record;
    else
      record = next(parent_record, getMove());
    if (record 
	&& (! record->moves.empty() 
	    || (record->finalByDominance() 
		&& (! record->finalByDominance()->moves.empty()))))
      setExpandable(true);
    if (show_side_nodes) {
      setText(1, proofString(record));
      setText(2, disproofString(record));
    }
  }

  int numMoves;
  const osl::CheckHashRecord *parent_record, *record;
  bool is_attack;
};

void CheckMoveItem::setOpen(bool open)
{
  if (open && childCount() == 0)
  {
    const osl::CheckHashRecord *target 
      = (record && record->finalByDominance())
      ? record->finalByDominance()
      : record;
    if (depth() >= 256 || !target || target->moves.empty())
    {
      setExpandable(false);
      return;
    }
#if 0
    // FIXME: sometimes, this makes some nodes disabled even after
    // setUpdatesEnabled(true) called.
    listView()->setUpdatesEnabled(false);
#endif
    if (is_attack)
      addItemDefense(this, target);
    else
      addItemAttack(this, target);
#if 0
    listView()->setUpdatesEnabled(true);
#endif
  }
  Q3ListViewItem::setOpen(open);
}

void CheckMoveItem::paintCell(QPainter *p, const QColorGroup &cg,
			      int column, int width, int align)
{
  if (column == 0 && numMoves < 0)
  {
    QColorGroup color_group(cg);
    QColor side_color("gray");
    color_group.setColor(QColorGroup::Text, side_color);
    MoveTreeItem::paintCell(p, color_group, column, width, align);
  }
  else
    MoveTreeItem::paintCell(p, cg, column, width, align);
}


#if QT_VERSION < 0x040000
class MoveCountTip : public QToolTip
{
public:
  MoveCountTip(QWidget *parent, Q3ListView *w) : QToolTip(parent), listView(w) {
  }
protected:
  virtual void maybeTip(const QPoint &pos);
private:
  Q3ListView *listView;
};

void MoveCountTip::maybeTip(const QPoint &pos)
{
  CheckMoveItem *item = (CheckMoveItem *)listView->itemAt(pos);
  if (item)
  {
    QRect r = listView->itemRect(item);
    QString s;
    s.sprintf("%d %s", item->getNumMoves(), "手");
    tip(r, s);
  }
}
#endif

CheckMoveViewer::CheckMoveViewer(QWidget *parent, const char *name)
  : MoveTree(parent, name)
{
  setRootIsDecorated(true);
  addColumn("Move");
  if (show_side_nodes) {
    addColumn("proof");
    addColumn("disproof");
    setColumnAlignment(1, Qt::AlignRight);
    setColumnAlignment(2, Qt::AlignRight);
  }
#if QT_VERSION < 0x040000
  tip = new MoveCountTip(viewport(), this);
#endif
}

CheckMoveViewer::~CheckMoveViewer()
{
#if QT_VERSION < 0x040000
  delete tip;
#endif
}

bool CheckMoveViewer::analyze(const osl::state::SimpleState &sstate,
			      int limit, bool change_turn)
{
  int table_size = 20000000;
  check_state result;
  bool search_again = true;

  while (search_again)
  {
    result = analyze(sstate, table_size, limit, change_turn);
    search_again = false;

    if (result == UNKNOWN)
    {
      QString nodeCount;
      nodeCount.sprintf("%s %ld\n", "ノード数",
			(long int)searcher->totalNodeCount());
      limit *= 2;
      if (table_size < limit)
	table_size *= 2;
      int ret = QMessageBox::question(this, "Checkmate Search",
				      nodeCount +
				      QString("Unknown, Search again with limit %1 size %2 ?").arg(limit).arg(table_size),
				      QMessageBox::Yes,
				      QMessageBox::No | QMessageBox::Default);
      if (ret == QMessageBox::Yes)
      {
	search_again = true;
      }
    }
    else
    {
      QString message;
      if (result == CHECKMATE)
	message = "Checkmate";
      else if (result == NO_CHECKMATE)
	message = "No Checkmate";
      else if (result == NO_CHECKMATE_LOOP)
	message = "No Checkmate (loop)";

      QString nodeCount;
      nodeCount.sprintf("\n%s %ld", "ノード数",
			(long int)searcher->totalNodeCount());
      message.append(nodeCount);
      QMessageBox::information(this, "Checkmate State", message);
    }
  }
  return result == CHECKMATE;
}

CheckMoveViewer::check_state CheckMoveViewer::analyze(const osl::state::SimpleState &sstate,
						      int table_size,
						      int limit, bool change_turn)
{
  clear();
  searcher.reset(new searcher_t(table_size));

  osl::Move checkmateMove;
  osl::checkmate::AttackOracleAges age;
  osl::state::HashEffectState state(sstate);
  const bool king_in_check
    = osl::EffectUtil::isKingInCheck(state.getTurn(), state);
  if (change_turn && (!king_in_check))
    state.changeTurn();
  const osl::PathEncoding path(state.getTurn());
  const bool is_defense = king_in_check && change_turn;
  const bool win 
    = (is_defense
       ? searcher->isLosingState(limit, state, state.getHash(), path)
       : searcher->isWinningState(limit, state, state.getHash(), path, checkmateMove, age));

  const searcher_t::table_t& table
    = searcher->getTable(is_defense ? alt(state.getTurn()) : state.getTurn());
  const osl::checkmate::CheckHashRecord *record = table.find(state.getHash());
  assert(record);
  if (win || show_side_nodes)
  {
    if (!change_turn && !king_in_check)
      addItemAttack(this, record);
    else if (king_in_check)
    {
      addItemDefense(this, record);
    }
    else
    {
      assert(change_turn && !king_in_check);
      CheckMoveItem *item = new CheckMoveItem(this,
					      osl::Move::PASS(osl::alt(path.turn())),
					      0, record, false);
      addItemAttack(item, record);
    }
  }

  check_state result = UNKNOWN;
  if (record->proofDisproof().isCheckmateSuccess())
  {
    result = CHECKMATE;
  }
  else if (record->proofDisproof().isCheckmateFail())
  {
    result = NO_CHECKMATE;
  }
  else if (record->findLoop(path, table.getTwinTable()))
  {
    result = NO_CHECKMATE_LOOP;
  }
  
  return result;
}

void CheckMoveViewer::showContextMenu(Q3PopupMenu *contextMenu)
{
  contextMenu->insertSeparator();
  Q3Action *showRecordAction = new Q3Action("Dump Record Data", 0,
					    contextMenu);
  showRecordAction->addTo(contextMenu);
  connect(showRecordAction, SIGNAL(activated()),
	  this, SLOT(showRecord()));

  Q3Action *showParentAction = new Q3Action("Dump Parent Record", 0,
					    contextMenu);
  showParentAction->addTo(contextMenu);
  connect(showParentAction, SIGNAL(activated()),
	  this, SLOT(showParentRecord()));
}

void CheckMoveViewer::showRecord(const osl::CheckHashRecord *record)
{
  if (! record)
    return;
  
  std::ostringstream oss(std::ostringstream::out);
  record->dump(oss, 1);
  const std::string &record_string = oss.str();
  QMessageBox::information(this, "QuiescenceRecord Dump",
			   QString(record_string.c_str()), QMessageBox::Ok);
}

void CheckMoveViewer::showRecord()
{
  CheckMoveItem *item = dynamic_cast<CheckMoveItem*>(selectedItem());
  if (!item)
    return;
  showRecord(item->getRecord());
}

void CheckMoveViewer::showParentRecord()
{
  CheckMoveItem *item = dynamic_cast<CheckMoveItem*>(selectedItem());
  if (!item)
    return;
  showRecord(item->getParent());
}

CheckmateViewer::CheckmateViewer(QWidget *parent, const char *name)
  : BoardAndListTabChild(parent, name)
{
  moveTree = new CheckMoveViewer(this);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);
  mainLayout->addWidget(moveTree);

  init();
}

bool CheckmateViewer::analyze(const osl::state::SimpleState &state,
			      int node_limit, bool change_turn)
{
  initialState = state;
  board->setState(state);
  return ((CheckMoveViewer *)moveTree)->analyze(state, node_limit,
						change_turn);
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
