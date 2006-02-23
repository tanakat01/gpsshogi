#include "checkmateViewer.h"
#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"
#include "osl/checkmate/analyzer/proofTreeDepth.h"
#include "osl/effect_util/effectUtil.h"
#include "osl/apply_move/applyMove.h"

#include <qmessagebox.h>
#include <qtooltip.h>
#include <qlayout.h>

using gpsshogi::gui::Util;

class CheckMoveItem : public MoveTreeItem
{
public:
  CheckMoveItem(MoveTree *parent, osl::Move move, int moves) :
    MoveTreeItem(parent, move, move.isPass() ? "PASS" : Util::moveToString(move)),
    numMoves(moves) {
  }
  CheckMoveItem(MoveTreeItem *parent, osl::Move move, int moves) :
    MoveTreeItem(parent, move, move.isPass() ? "PASS" : Util::moveToString(move)),
    numMoves(moves) {
  }
  bool isBestMove() const {
    return true;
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
private:
  osl::Move move;
  int numMoves;
};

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

// This method assumes that record is in attacking state
void CheckMoveViewer::addItem(CheckMoveItem *parent,
			      const osl::CheckHashRecord *record)
{
  if (!record->bestMove)
    return;

  CheckMoveItem *item;

  {
    osl::checkmate::analyzer::ProofTreeDepth depth_analyzer;
    int numMoves = 0;
    if (record->bestMove->record)
      numMoves = depth_analyzer.depth(record->bestMove->record, false) + 1;
    if (parent)
      item = new CheckMoveItem(parent,
			       record->bestMove->move,
			       numMoves);
    else
      item = new CheckMoveItem(this,
			       record->bestMove->move,
			       numMoves);
  }

  const osl::CheckHashRecord *defenseRecord = record->bestMove->record;
  if (!defenseRecord)
    return;

  for (osl::checkmate::CheckMoveList::const_iterator i = defenseRecord->moves.begin();
       i != defenseRecord->moves.end(); i++)
  {
    osl::checkmate::analyzer::ProofTreeDepth depth_analyzer;
    int defenseMoves = 0;
    if (i->record)
      defenseMoves = depth_analyzer.depth(i->record, true) + 1;
    CheckMoveItem *newItem = new CheckMoveItem(item,
					       i->move,
					       defenseMoves);
    if (i->record)
      addItem(newItem, i->record);
  }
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
			searcher->totalNodeCount());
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
			searcher->totalNodeCount());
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
  if (win)
  {
    if (!change_turn && !king_in_check)
      addItem(NULL, record);
    else if (change_turn && !king_in_check)
    {
      CheckMoveItem *item = new CheckMoveItem(this,
					      osl::Move::PASS(osl::alt(path.turn())),
					      0);
      addItem(item, record);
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
