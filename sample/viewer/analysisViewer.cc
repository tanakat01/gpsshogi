#include "analysisViewer.h"
#include "moveTree.h"
#include "searchdialog.h"

#include "osl/search/simpleHashTable.h"
#include "osl/search/simpleHashRecord.h"
#include "osl/eval/compositEval.h"
#include "osl/apply_move/applyMove.h"
#include "osl/game_playing/mtdfPlayer.h"
#include "osl/game_playing/gameState.h"

#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"

#include <qlayout.h>
#include <qlistview.h>
#include <qspinbox.h>
#include <qpopupmenu.h>
#include <qaction.h>

#include <boost/scoped_ptr.hpp>

using gpsshogi::gui::Util;

class MoveListItem : public QListViewItem
{
public:
  MoveListItem(QListView *parent, osl::Move m, int v)
    : QListViewItem(parent, gpsshogi::gui::Util::moveToString(m),
		    QString("%1").arg(v)),
      move(m), value(v) {
  }
  int compare(QListViewItem *i, int col, bool ascending) const;
private:
  osl::Move move;
  int value;
};

int MoveListItem::compare(QListViewItem *i, int col, bool ascending) const
{
  if (col == 1)
  {
    MoveListItem *mi = (MoveListItem *)i;
    if (value == mi->value)
      return 0;
    else if (value < mi->value)
      return -1;
    else
      return 1;
  }
  else
    return key(col, ascending).compare(i->key(col, ascending));
}

class MoveTreeItem : public QListViewItem
{
public:
  MoveTreeItem(QListView *parent, osl::Move m, int v,
	       bool bestMove,
	       const osl::search::SimpleHashRecord *record)
    : QListViewItem(parent, Util::moveToString(m), QString("%1").arg(v),
		    QString("%1").arg(record ? record->lowerBound : 0),
		    QString("%1").arg(record ? record->upperBound : 0)),
      move(m), value(v), bestMove(bestMove), record(record) {
  }
  MoveTreeItem(QListViewItem *parent, osl::Move m, int v, bool bestMove,
	       const osl::search::SimpleHashRecord *record)
    : QListViewItem(parent, Util::moveToString(m), QString("%1").arg(v),
		    QString("%1").arg(record ? record->lowerBound : 0),
		    QString("%1").arg(record ? record->upperBound : 0)),
      move(m), value(v), bestMove(bestMove), record(record) {
  }
  void setOpen(bool);
  osl::Move getMove() const {
    return move;
  }
  bool isBestMove() const {
    return bestMove;
  }
  void paintCell(QPainter *p, const QColorGroup &cg,
		 int column, int width, int align);
  int compare(QListViewItem *i, int col, bool ascending) const;
private:
  osl::Move move;
  int value;
  bool bestMove;
  const osl::search::SimpleHashRecord *record;
};

void MoveTreeItem::setOpen(bool open)
{
  if (open && ! childCount() && record)
  {
    if (record->moves.size() == 0)
    {
      setExpandable(false);
    }

    listView()->setUpdatesEnabled(false);

    for (osl::search::SearchMoveSet::const_iterator it
	   = record->moves.begin();
	 it != record->moves.end(); it++)
    {
      QListViewItem *item =
	new MoveTreeItem(this,
			 it->getMove(),
			 it->getLogProb(),
			 it->getMove() == record->bestMove.getMove(),
			 it->record);
      if (it->record && it->record->moves.size() > 0)
	item->setExpandable(true);
    }

    listView()->setUpdatesEnabled(true);
  }
  QListViewItem::setOpen(open);
}

void MoveTreeItem::paintCell(QPainter *p, const QColorGroup &cg,
		 int column, int width, int align)
{
  if (column == 0 && bestMove)
  {
    QColor bestColor("blue");
    QColorGroup colorGroup(cg);
    colorGroup.setColor(QColorGroup::Text, bestColor);
    QListViewItem::paintCell(p, colorGroup, column, width, align);
  }
  else
    QListViewItem::paintCell(p, cg, column, width, align);
}

int MoveTreeItem::compare(QListViewItem *i, int col, bool ascending) const
{
  if (col == 0 && isBestMove())
    return -1;
  else if (col == 0 && ((MoveTreeItem *)i)->isBestMove())
    return 1;
  else
    return key(col, ascending).compare(i->key(col, ascending));
}

void MoveTree::contextMenuEvent(QContextMenuEvent *event)
{
  QPopupMenu contextMenu(this);
  QAction *expandBestAction = new QAction("Expand Best", 0, &contextMenu);
  connect(expandBestAction, SIGNAL(activated()),
	  this, SLOT(expandBest()));
  expandBestAction->addTo(&contextMenu);
  QAction *expandAllAction = new QAction("Expand All", 0, &contextMenu);
  connect(expandAllAction, SIGNAL(activated()),
	  this, SLOT(expandAll()));
  expandAllAction->addTo(&contextMenu);
  QAction *closeAllAction = new QAction("Close All", 0, &contextMenu);
  connect(closeAllAction, SIGNAL(activated()),
	  this, SLOT(closeAll()));
  closeAllAction->addTo(&contextMenu);
  contextMenu.exec(event->globalPos());
}

void MoveTree::expandAll()
{
  MoveTreeItem *item = (MoveTreeItem *) selectedItem();
  if (!item)
    return;

  QListViewItemIterator it(item);
  while (it.current())
  {
    if (it.current()->isExpandable())
      it.current()->setOpen(true);
    ++it;
  }
}

void MoveTree::closeAll()
{
  MoveTreeItem *item = (MoveTreeItem *) selectedItem();
  if (!item)
    return;

  for (QListViewItemIterator it(item);
       it.current(); it++)
  {
    if (it.current()->isExpandable())
      it.current()->setOpen(false);
  }
}

void MoveTree::expandBest()
{
  expandBestChildren((MoveTreeItem *) selectedItem());
}

void MoveTree::expandBestChildren(MoveTreeItem *item)
{
  if (!item)
    return;

  item->setOpen(true);
  for (MoveTreeItem *child = (MoveTreeItem *)item->firstChild();
       child;
       child = (MoveTreeItem *)child->nextSibling())
  {
    if (child->isBestMove())
    {
      child->setOpen(true);
      expandBestChildren(child);
      break;
    }
  }
}

AnalysisViewer::AnalysisViewer(QWidget *parent, const char *name)
  : TabChild(parent, name), numMoves(0)
{
  board = new gpsshogi::gui::Board(osl::state::SimpleState(osl::HIRATE), this);
  board->setManualMovement(false);

  moveTree = new MoveTree(this);
  moveTree->addColumn("Move");
  moveTree->addColumn("Probability");
  moveTree->addColumn("Lower Bound");
  moveTree->addColumn("Upper Bound");
  moveTree->setRootIsDecorated(true);

  moveList = new QListView(this);
  moveList->addColumn("Move");
  moveList->addColumn("Value");

  QVBoxLayout *moveLayout = new QVBoxLayout;
  moveLayout->addWidget(moveTree);
  moveLayout->addWidget(moveList);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);
  mainLayout->addLayout(moveLayout);

  player = new osl::game_playing::CompositMtdfPlayer;

  connect(moveTree, SIGNAL(clicked(MoveTreeItem *, const QPoint&, int)),
	  this, SLOT(updateBoard(MoveTreeItem *)));
  connect(board, SIGNAL(statusChanged()),
	  this, SIGNAL(statusChanged()));
}

AnalysisViewer::~AnalysisViewer()
{
  delete player;
}

QSize AnalysisViewer::sizeHint() const
{
  return moveTree->sizeHint();
}

void AnalysisViewer::updateBoard(MoveTreeItem *item)
{
  osl::stl::vector<osl::Move> moves;
  for (; item; item = (MoveTreeItem *)item->parent())
  {
    moves.push_back(item->getMove());
  }
  osl::state::SimpleState newState(state);
  for (int i = moves.size() - 1; i >= 0; i--)
  {
    osl::ApplyMoveOfTurn::doMove(newState, moves[i]);
  }
  numMoves = moves.size();
  board->setState(newState); 
}

void AnalysisViewer::addItem(const osl::search::SimpleHashRecord *record)
{
  for (osl::search::SearchMoveSet::const_iterator it
	 = record->moves.begin();
       it != record->moves.end(); it++)
  {
    QListViewItem *item =
      new MoveTreeItem(moveTree,
		       it->getMove(),
		       it->getLogProb(),
		       it->getMove() == record->bestMove.getMove(),
		       it->record);
    if (it->record && it->record->moves.size() > 0)
      item->setExpandable(true);
  }
}

bool AnalysisViewer::analyze(const osl::state::SimpleState& s)
{
  board->setState(s);
  state = s;

  boost::scoped_ptr<SearchDialog> dialog(new SearchDialog);
  int result = dialog->exec();
  if (result != QDialog::Accepted)
  {
    return false;
  }
  // TODO: Provide a way to change algorithm from search dialog
  player->setDepthLimit(dialog->depthLimitBox->value(),
		       dialog->initialDepthLimitBox->value(),
		       dialog->deepningStepBox->value());
  player->setNodeLimit(dialog->nodeLimitBox->value());
  player->setTableLimit(dialog->tableSizeLimitBox->value(),
		       dialog->tableRecordLimitBox->value());
  osl::game_playing::GameState gameState(s);
  const osl::Move bestMove =
    player->searchWithSecondsForThisMove(gameState,
					 dialog->searchTimeBox->value());

  const osl::search::SimpleHashTable& table = *player->table();
  const osl::HashKey& key = gameState.state().getHash();
  const osl::search::SimpleHashRecord *record = table.find(key);

  moveTree->clear();
  
  if (record)
  {
    addItem(record);
  }
  bestMoves(record, s);

  return true;
}

void AnalysisViewer::bestMoves(const osl::search::SimpleHashRecord *record,
			       const osl::state::SimpleState& state)
{
  for (osl::search::SearchMoveSet::const_iterator it
	 = record->moves.begin();
       it != record->moves.end(); it++)
    {
      osl::state::SimpleState s(state);
      osl::ApplyMoveOfTurn::doMove(s, it->getMove());
      new MoveListItem(moveList, it->getMove(), getLeafValue(it->record, s));
    }
}

int AnalysisViewer::getLeafValue(const osl::search::SimpleHashRecord *r,
				 const osl::state::SimpleState& s)
{
  osl::state::SimpleState state(s);
  const osl::search::SimpleHashRecord *prevRecord = 0;
  for (const osl::search::SimpleHashRecord *record = r;
       record && !record->bestMove.getMove().isPass();
       record = record->bestMove.record)
  {
    osl::ApplyMoveOfTurn::doMove(state, record->bestMove.getMove());
    prevRecord = record;
  }
  if (prevRecord)
  {
    return prevRecord->qrecord.lower_bound;
  }
  else
  {
    osl::state::HashEffectState hState(state);
    osl::eval::CompositEval eval(hState);
    return eval.value();
  }
}

void AnalysisViewer::toInitialState()
{
  board->setState(state);
}

osl::Player AnalysisViewer::turn() const
{
  return board->getState().getTurn();
}

int AnalysisViewer::moveCount() const
{
  return numMoves;
}

void AnalysisViewer::forward()
{
  MoveTreeItem *item = (MoveTreeItem *)moveTree->selectedItem();
  if (item)
  {
    item->setOpen(true);
  }
  for (MoveTreeItem *child =
	 (MoveTreeItem *)(item ? item->firstChild() : moveTree->firstChild());
       child;
       child = (MoveTreeItem *)child->nextSibling())
  {
    if (child->isBestMove())
    {
      updateBoard(child);
      moveTree->setSelected(child, true);
      break;
    }
  }
}

void AnalysisViewer::backward()
{
  MoveTreeItem *item = (MoveTreeItem *)moveTree->selectedItem();
  if (item && item->parent())
  {
    updateBoard((MoveTreeItem *)item->parent());
    moveTree->setSelected(item->parent(), true);
  }
  else
  {
    updateBoard(0);
    if (item)
      moveTree->setSelected(item, false);
  }
}

const osl::state::SimpleState& AnalysisViewer::getState() const
{
  return board->getState();
}

void AnalysisViewer::toggleOrientation()
{
  board->toggleOrientation();
}

