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
private:
  osl::Move move;
  int numMoves;
};

class MoveCountTip : public QToolTip
{
public:
  MoveCountTip(QWidget *parent, QListView *w) : QToolTip(parent), listView(w) {
  }
protected:
  virtual void maybeTip(const QPoint &pos);
private:
  QListView *listView;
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

CheckMoveViewer::CheckMoveViewer(QWidget *parent, const char *name)
  : MoveTree(parent, name)
{
  searcher = new searcher_t(20000000);
  setRootIsDecorated(true);
  addColumn("Move");
  tip = new MoveCountTip(viewport(), this);
}

CheckMoveViewer::~CheckMoveViewer()
{
  delete searcher;
  delete tip;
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
  clear();
  osl::Move checkmateMove;
  unsigned short age = 0;
  osl::state::HashEffectState state(sstate);
  const bool king_in_check
    = osl::EffectUtil::isKingInCheck(state.getTurn(), state);
  if (change_turn && (!king_in_check))
    state.changeTurn();
  const osl::PathEncoding path(state.getTurn());
  const bool is_defense = king_in_check && change_turn;
  const bool win 
    = (is_defense
       ? searcher->isLosingStateSlow(limit, state, path, age)
       : searcher->isWinningStateSlow(limit, state, path,
				      checkmateMove, age));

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

  QString message = "Unknown";
  if (record->proofDisproof().isCheckmateSuccess())
  {
    message = QString("Checkmate ");
    if (! is_defense)
      message.append(Util::moveToString(checkmateMove));
  }
  else if (record->proofDisproof().isCheckmateFail())
    message = "No Checkmate";
  else if (record->findLoop(path, table.getTwinTable()))
    message = "No Checkmate (loop)";
  
  QString nodeCount;
  nodeCount.sprintf("\n%s %ld", "ノード数",
		    searcher->searcher(osl::BLACK).getTotalNodeCount()
		    + searcher->searcher(osl::WHITE).getTotalNodeCount());
  message.append(nodeCount);
  QMessageBox::information(this, "Checkmate State", message);

  return win;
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
