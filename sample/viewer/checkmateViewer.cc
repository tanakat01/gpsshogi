#include "checkmateViewer.h"
#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"
#include "osl/checkmate/analyzer/proofTreeDepth.h"
#include "osl/apply_move/applyMove.h"

#include <qmessagebox.h>
#include <qtooltip.h>
#include <qlayout.h>

using gpsshogi::gui::Util;

class CheckMoveItem : public QListViewItem
{
public:
  CheckMoveItem(QListView *parent, osl::Move move, int moves) :
    QListViewItem(parent, Util::moveToString(move)),
    move(move), numMoves(moves) {
  }
  CheckMoveItem(QListViewItem *parent, osl::Move move, int moves) :
    QListViewItem(parent, Util::moveToString(move)),
    move(move), numMoves(moves) {
  }
  osl::Move getMove() const {
    return move;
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
  : QListView(parent, name)
{
  searcher = new searcher_t(20000000, false);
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

bool CheckMoveViewer::analyze(const osl::state::SimpleState &sstate)
{
  clear();
  int limit = 100000;
  osl::Move checkmateMove;
  unsigned short age = 0;
  osl::state::HashEffectState state(sstate);
  // if searching for non-turn player, call state.changeTurn here.
  const osl::PathEncoding path(state.getTurn());
  const bool win = searcher->isWinningStateSlow(limit, state, path,
						checkmateMove, age);
  if (win)
  {
    const searcher_t::table_t& table = searcher->getTable(state.getTurn());
    const osl::checkmate::CheckHashRecord *record = table.find(state.getHash());
    addItem(NULL, record);
  }

  // check record->proofDisproof
  QMessageBox::information(this, "Checkmate State",
			   (win ? QString("Checkmate ").append(Util::moveToString(checkmateMove)) : QString("No Checkmate")));

  return win;
}

CheckmateViewer::CheckmateViewer(QWidget *parent, const char *name)
  : TabChild(parent, name), numMoves(0)
{
  board = new gpsshogi::gui::Board(osl::state::SimpleState(osl::HIRATE), this);
  moveViewer = new CheckMoveViewer(this);
  board->setManualMovement(false);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);
  mainLayout->addWidget(moveViewer);

  connect(moveViewer, SIGNAL(clicked(QListViewItem *, const QPoint&, int)),
	  this, SLOT(updateBoard(QListViewItem *)));
}

bool CheckmateViewer::analyze(const osl::state::SimpleState &state)
{
  initialState = state;
  board->setState(state);
  return moveViewer->analyze(state);
}

void CheckmateViewer::updateBoard(QListViewItem *i)
{
  CheckMoveItem *item = (CheckMoveItem *)i;
  osl::stl::vector<osl::Move> moves;
  for (; item; item = (CheckMoveItem *)item->parent())
  {
    moves.push_back(item->getMove());
  }
  osl::state::SimpleState newState(initialState);
  for (int i = moves.size() - 1; i >= 0; i--)
  {
    osl::ApplyMoveOfTurn::doMove(newState, moves[i]);
  }
  numMoves = moves.size();
  board->setState(newState); 
}

const osl::state::SimpleState& CheckmateViewer::getState() const
{
  return board->getState();
}

void CheckmateViewer::toggleOrientation()
{
  board->toggleOrientation();
}

