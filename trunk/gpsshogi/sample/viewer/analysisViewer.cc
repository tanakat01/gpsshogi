#include "analysisViewer.h"
#include "moveTree.h"
#include "searchdialog.h"

#include "osl/search/simpleHashTable.h"
#include "osl/search/simpleHashRecord.h"
#include "osl/eval/compositEval.h"
#include "osl/apply_move/applyMove.h"
#include "osl/game_playing/mtdfPlayer.h"
#include "osl/sennichite.h"

#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"

#include <qlayout.h>
#include <qlistview.h>
#include <qspinbox.h>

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

class SearchMoveTreeItem : public MoveTreeItem
{
public:
  SearchMoveTreeItem(MoveTree *parent, osl::Move m, int v,
		     bool bestMove,
		     const osl::search::SimpleHashRecord *record)
    : MoveTreeItem(parent, m,
		   Util::moveToString(m), QString("%1").arg(v),
		   (record && record->lowerLimit >= 0) ?
		   QString("%1").arg(record->lowerBound) :
		   "*",
		   (record && record->upperLimit >= 0) ?
		   QString("%1").arg(record->upperBound) :
		   "*",
		   record ? QString("%1").arg(record->lowerLimit) : "*",
		   record ? QString("%1").arg(record->upperLimit) : "*"),
      value(v), bestMove(bestMove), record(record) {
  }
  SearchMoveTreeItem(MoveTreeItem *parent, osl::Move m, int v, bool bestMove,
		     const osl::search::SimpleHashRecord *record)
    : MoveTreeItem(parent, m,
		   Util::moveToString(m), QString("%1").arg(v),
		   (record && record->lowerLimit >= 0) ?
		   QString("%1").arg(record->lowerBound) :
		   "*",
		   (record && record->upperLimit >= 0) ?
		   QString("%1").arg(record->upperBound) :
		   "*",
		   record ? QString("%1").arg(record->lowerLimit) : "*",
		   record ? QString("%1").arg(record->upperLimit) : "*"),
      value(v), bestMove(bestMove), record(record) {
  }
  void setOpen(bool);
  bool isBestMove() const {
    return bestMove;
  }
  void paintCell(QPainter *p, const QColorGroup &cg,
		 int column, int width, int align);
  int compare(QListViewItem *i, int col, bool ascending) const;
  MoveTreeItem *bestChild() const;
private:
  int value;
  bool bestMove;
  const osl::search::SimpleHashRecord *record;
};

void SearchMoveTreeItem::setOpen(bool open)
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
	new SearchMoveTreeItem(this,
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

void SearchMoveTreeItem::paintCell(QPainter *p, const QColorGroup &cg,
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

int SearchMoveTreeItem::compare(QListViewItem *i, int col, bool ascending) const
{
  if (col == 0 && isBestMove())
    return -1;
  else if (col == 0 && ((SearchMoveTreeItem *)i)->isBestMove())
    return 1;
  else
    return key(col, ascending).compare(i->key(col, ascending));
}

AnalysisViewer::AnalysisViewer(QWidget *parent, const char *name)
  : BoardAndListTabChild(parent, name)
{
  moveTree = new MoveTree(this);
  connect(moveTree, SIGNAL(clicked(QListViewItem *, const QPoint&, int)),
	  this, SLOT(updateBoardSlot(QListViewItem *)));
  board->setManualMovement(false);

  moveTree->addColumn("Move");
  moveTree->addColumn("Probability");
  moveTree->addColumn("Lower Bound");
  moveTree->addColumn("Upper Bound");
  moveTree->addColumn("Lower Limit");
  moveTree->addColumn("Upper Limit");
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
}

AnalysisViewer::~AnalysisViewer()
{
  delete player;
}

QSize AnalysisViewer::sizeHint() const
{
  return moveTree->sizeHint();
}

void AnalysisViewer::addItem(const osl::search::SimpleHashRecord *record)
{
  for (osl::search::SearchMoveSet::const_iterator it
	 = record->moves.begin();
       it != record->moves.end(); it++)
  {
    QListViewItem *item =
      new SearchMoveTreeItem(moveTree,
			     it->getMove(),
			     it->getLogProb(),
			     it->getMove() == record->bestMove.getMove(),
			     it->record);
    if (it->record && it->record->moves.size() > 0)
      item->setExpandable(true);
  }
}

bool AnalysisViewer::analyze(const osl::state::SimpleState& s,
			     const osl::stl::vector<osl::Move> &moves)
{
  initialState = s;
  osl::game_playing::GameState gameState(s);
  for (int i = 0; i < (int)moves.size(); i++)
  {
    gameState.pushMove(moves[i]);
    osl::ApplyMoveOfTurn::doMove(initialState, moves[i]);
  }
  board->setState(initialState);
  return analyze(gameState);
}

bool AnalysisViewer::analyze(const osl::game_playing::GameState& gameState)
{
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
  bestMoves(record);

  return true;
}

void AnalysisViewer::bestMoves(const osl::search::SimpleHashRecord *record)
{
  for (osl::search::SearchMoveSet::const_iterator it
	 = record->moves.begin();
       it != record->moves.end(); it++)
  {
    osl::state::SimpleState s(initialState);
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
