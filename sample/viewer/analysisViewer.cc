#include "analysisViewer.h"
#include "moveTree.h"
#include "searchdialogimpl.h"

#include "osl/search/simpleHashTable.h"
#include "osl/search/simpleHashRecord.h"
#include "osl/eval/compositEval.h"
#include "osl/apply_move/applyMove.h"
#include "osl/game_playing/mtdfPlayer.h"
#include "osl/game_playing/alphaBetaPlayer.h"
#include "osl/sennichite.h"

#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"

#include <qlayout.h>
#include <qlistview.h>
#include <qspinbox.h>
#include <qcombobox.h>

#include <boost/scoped_ptr.hpp>

using gpsshogi::gui::Util;

const QString AnalysisViewer::COMPOSITE_MTDF = QString("Composite MTDF");
const QString AnalysisViewer::PAIR_MTDF = QString("Pair MTDF");
const QString AnalysisViewer::PLAIN_MTDF = QString("Piece Only MTDF");
const QString AnalysisViewer::COMPOSITE_ALPHA_BETA = QString("Composite Alpha Beta");
const QString AnalysisViewer::PAIR_ALPHA_BETA = QString("Pair Alpha Beta");
const QString AnalysisViewer::PLAIN_ALPHA_BETA = QString("Piece Only Alpha Beta");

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
		     bool bestMove, int winState,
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
      value(v), bestMove(bestMove), winState(winState), record(record) {
  }
  SearchMoveTreeItem(MoveTreeItem *parent, osl::Move m, int v, bool bestMove,
		     int winState,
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
      value(v), bestMove(bestMove), winState(winState), record(record) {
  }
  void setOpen(bool);
  bool isBestMove() const {
    return bestMove;
  }
  void paintCell(QPainter *p, const QColorGroup &cg,
		 int column, int width, int align);
  int compare(QListViewItem *i, int col, bool ascending) const;
  MoveTreeItem *bestChild() const;
  const osl::search::SimpleHashRecord *getRecord() const {
    return record;
  }
private:
  int value;
  bool bestMove;
  int winState;
  const osl::search::SimpleHashRecord *record;
public:
  static const int CHECKMATE_WIN = 0;
  static const int CHECKMATE_LOSE = 1;
  static const int NO_CHECKMATE = 2;
};

#include <iostream>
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
      if (record->threatmate.maybeThreatmate() && it->record &&
	  it->record->lowerLimit == osl::search::SearchTable::CheckmateSpecialDepth &&
	  !it->record->bestMove.getMove().isPass())
	continue;

      int winState = NO_CHECKMATE;
      if (record->lowerLimit == osl::search::SearchTable::CheckmateSpecialDepth &&
	  !record->bestMove.getMove().isPass() &&
	  it->getMove() == record->bestMove.getMove())
	winState = CHECKMATE_WIN;
      else if (it->record &&
	       it->record->lowerLimit == osl::search::SearchTable::CheckmateSpecialDepth &&
	       !it->record->bestMove.getMove().isPass())
	winState = CHECKMATE_LOSE;

      QListViewItem *item =
	new SearchMoveTreeItem(this,
			       it->getMove(),
			       it->getLogProb(),
			       it->getMove() == record->bestMove.getMove(),
			       winState,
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
  if (column == 0)
  {
    QColorGroup colorGroup(cg);
    QColor bestColor(colorGroup.text());
    if (winState == CHECKMATE_WIN)
    {
      bestColor =  QColor("red");
    }
    else if (winState == CHECKMATE_LOSE)
    {
      bestColor = QColor("gray");
    }
    else if (record && record->threatmate.maybeThreatmate())
    {
      bestColor = QColor("purple");
    }
    else if (bestMove)
    {
      bestColor =  QColor("blue");
    }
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
  : BoardAndListTabChild(parent, name),
    algorithmIndex(0),
    depthLimit(SearchDialogImpl::DEFAULT_NODE_DEPTH_LIMIT),
    initialDepthLimit(SearchDialogImpl::DEFAULT_NODE_INITIAL_DEPTH_LIMIT),
    deepningStep(SearchDialogImpl::DEFAULT_NODE_DEEPNING_STEP),
    nodeLimit(SearchDialogImpl::DEFAULT_NODE_LIMIT),
    tableSizeLimit(SearchDialogImpl::DEFAULT_TABLE_SIZE_LIMIT),
    tableRecordLimit(SearchDialogImpl::DEFAULT_TABLE_RECORD_LIMIT),
    searchTime(SearchDialogImpl::DEFAULT_TIME)
{
  moveTree = new MoveTree(this);
  connect(moveTree, SIGNAL(clicked(QListViewItem *, const QPoint&, int)),
	  this, SLOT(updateBoardSlot(QListViewItem *)));
  connect(moveTree, SIGNAL(returnPressed(QListViewItem *)),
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
    int winState = SearchMoveTreeItem::NO_CHECKMATE;
    if (record->lowerLimit == osl::search::SearchTable::CheckmateSpecialDepth &&
	!record->bestMove.getMove().isPass() &&
	it->getMove() == record->bestMove.getMove())
      winState = SearchMoveTreeItem::CHECKMATE_WIN;
    else if (it->record &&
	     it->record->lowerLimit == osl::search::SearchTable::CheckmateSpecialDepth &&
	     it->record->bestMove.getMove().isPass())
      winState = SearchMoveTreeItem::CHECKMATE_LOSE;

    QListViewItem *item =
      new SearchMoveTreeItem(moveTree,
			     it->getMove(),
			     it->getLogProb(),
			     it->getMove() == record->bestMove.getMove(),
			     winState,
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

void AnalysisViewer::saveSearchValue(const SearchDialogImpl& dialog)
{
  algorithmIndex = dialog.searchPlayerComboBox->currentItem();
  depthLimit = dialog.depthLimitBox->value();
  initialDepthLimit = dialog.initialDepthLimitBox->value();
  deepningStep = dialog.deepningStepBox->value();
  nodeLimit = dialog.nodeLimitBox->value();
  tableSizeLimit = dialog.tableSizeLimitBox->value();
  tableRecordLimit = dialog.tableRecordLimitBox->value();
  searchTime = dialog.searchTimeBox->value();
}

bool AnalysisViewer::analyze(const osl::game_playing::GameState& gameState)
{
  QStrList strList;
  strList.insert(0, PLAIN_ALPHA_BETA);
  strList.insert(0, PAIR_ALPHA_BETA);
  strList.insert(0, COMPOSITE_ALPHA_BETA);
  strList.insert(0, PLAIN_MTDF);
  strList.insert(0, PAIR_MTDF);
  strList.insert(0, COMPOSITE_MTDF);

  boost::scoped_ptr<SearchDialogImpl>
    dialog(new SearchDialogImpl(&strList,
				algorithmIndex,
				depthLimit,
				initialDepthLimit,
				deepningStep,
				nodeLimit,
				tableSizeLimit,
				tableRecordLimit,
				searchTime));
  int result = dialog->exec();
  if (result != QDialog::Accepted)
  {
    return false;
  }

  saveSearchValue(*dialog);
  const QString &searchAlgorithm = dialog->searchPlayerComboBox->currentText();
  if (searchAlgorithm == COMPOSITE_MTDF)
  {
    player.reset(new osl::game_playing::CompositMtdfPlayer);
  }
  else if (searchAlgorithm == PAIR_MTDF)
  {
    player.reset(new osl::game_playing::PairMtdfPlayer);
  }
  else if (searchAlgorithm == PLAIN_MTDF)
  {
    player.reset(new osl::game_playing::PlainMtdfPlayer);
  }
  else if (searchAlgorithm == COMPOSITE_ALPHA_BETA)
  {
    player.reset(new osl::game_playing::CompositAlphaBetaPlayer);
  }
  else if (searchAlgorithm == PAIR_ALPHA_BETA)
  {
    player.reset(new osl::game_playing::PairAlphaBetaPlayer);
  }
  else if (searchAlgorithm == PLAIN_ALPHA_BETA)
  {
    player.reset(new osl::game_playing::PlainAlphaBetaPlayer);
  }
  else
  {
    abort(); // shouldn't happen;
  }
  player->setVerbose(true);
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

const osl::search::SimpleHashRecord *AnalysisViewer::selectedRecord()
{
  SearchMoveTreeItem *item = (SearchMoveTreeItem *)moveTree->selectedItem();
  if (item)
  {
    return item->getRecord();
  }

  return 0;
}
