#include "analysisViewer.h"
#include "moveTree.h"
#include "searchdialogimpl.h"
#include "quiescenceTree.h"
#include "moveGeneratorDialog.h"

#include "osl/search/simpleHashTable.h"
#include "osl/search/simpleHashRecord.h"
#include "osl/search/moveGenerator.h"
#include "osl/search/fixedEval.h"
#include "osl/search/searchState2.h"
#include "osl/search/analyzer/recordSet_.h"
#include "osl/eval/progressEval.h"
#include "osl/apply_move/applyMove.h"
#include "osl/game_playing/mtdfPlayer.h"
#include "osl/game_playing/alphaBetaPlayer.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/container/moveVector.h"
#include "osl/effect_util/effectUtil.h"
#include "osl/sennichite.h"

#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"

#include <qlayout.h>
#include <qlistview.h>
#include <qspinbox.h>
#include <qcombobox.h>
#if QT_VERSION >= 0x040000
#include <Q3PopupMenu>
#include <Q3Action>
#include <Q3ProgressDialog>
#else
#include <qpopupmenu.h>
#include <qaction.h>
#include <qprogressdialog.h>
#define Q3PopupMenu QPopupMenu
#define Q3Action QAction
#define Q3ProgressDialog QProgressDialog
#endif
#include <qpushbutton.h>
#include <qmessagebox.h>
#include <qthread.h>
#include <qapplication.h>

#include <boost/scoped_ptr.hpp>
#include <sstream>
#include <unistd.h>
#include <time.h>

using gpsshogi::gui::Util;

const QString AnalysisViewer::EACH_PROGRESS_MTDF = QString("Each Progress MTDF");
const QString AnalysisViewer::PROGRESS_MTDF = QString("Progress MTDF");
const QString AnalysisViewer::PLAIN_MTDF = QString("Piece Only MTDF");
const QString AnalysisViewer::EACH_PROGRESS_ALPHA_BETA = QString("Each Progress Alpha Beta");
const QString AnalysisViewer::PROGRESS_ALPHA_BETA = QString("Progress Alpha Beta2");
const QString AnalysisViewer::PLAIN_ALPHA_BETA = QString("Piece Only Alpha Beta");


static void fillMoves(const osl::SimpleHashRecord* record,
		      const osl::SimpleState& sstate,
		      const osl::search::SimpleHashTable& table,
		      const osl::MoveStack& history)
{
  assert(record->is_king_in_check == osl::EffectUtil::isKingInCheck(sstate.getTurn(), sstate));
  osl::SimpleHashRecord *r = const_cast<osl::SimpleHashRecord*>(record);
  osl::MoveLogProbVector moves;
  osl::search::MoveGenerator generator;

  osl::NumEffectState state(sstate);
  osl::eval::ProgressEval eval(state);
  generator.init(2000, r, eval.progress32(), state, osl::Move());

  static osl::DualCheckmateSearcher<> c; // XXX
  osl::search::SearchState2 search_state(state, c);
  search_state.setHistory(history);
  generator.generateAll(state.getTurn(), search_state, moves);
  if (! record->is_king_in_check)
    moves.push_back(osl::MoveLogProb(osl::Move::PASS(state.getTurn()), 200));

  const osl::HashKey key = search_state.currentHash();
  for (osl::MoveLogProbVector::const_iterator p=moves.begin(); p!=moves.end(); ++p) {
    osl::SimpleHashRecord *new_record = const_cast<osl::SimpleHashRecord*>
      (table.find(key.newHashWithMove(p->getMove())));
    if (! new_record)
      continue;
    osl::search::SearchMove *sm = r->moves().assignIfBetter(*p);
    if (sm)
      sm->record = new_record;
  }
  osl::search::SearchMove best_move = r->bestMove();
  if (best_move.validMove()
      && ! r->lowerLimit() == osl::search::SearchTable::CheckmateSpecialDepth) {
    assert(r->moves().find(best_move.getMove()));
    if (! best_move.record) {
      best_move.record = const_cast<osl::SimpleHashRecord*>
	(table.find(key.newHashWithMove(best_move.getMove())));
      r->setBestMove(best_move);
    }
  }
}

static void fillMoves(const osl::SimpleHashRecord* record,
		      const osl::SimpleState& sstate,
		      osl::Move m,
		      const osl::search::SimpleHashTable& table)
{
  osl::SimpleState state = sstate;
  osl::ApplyMoveOfTurn::doMove(state, m);
  osl::MoveStack history;
  history.push(m);
  fillMoves(record, state, table, history);
}

static void fillMoves(const osl::SimpleHashRecord* record,
		      const osl::SimpleState& sstate,
		      const osl::MoveVector& moves,
		      const osl::search::SimpleHashTable& table)
{
  osl::SimpleState state = sstate;
  osl::MoveStack history;
  for (size_t i=0; i<moves.size(); ++i) {
    osl::ApplyMoveOfTurn::doMove(state, moves[i]);
    history.push(moves[i]);
  }
  fillMoves(record, state, table, history);
}


class MoveListItem : public Q3ListViewItem
{
public:
  MoveListItem(Q3ListView *parent, osl::Move m, int v, QString best_moves)
    : Q3ListViewItem(parent, gpsshogi::gui::Util::moveToString(m),
		    QString("%1").arg(v), best_moves),
      move(m), value(v) {
  }
  int compare(Q3ListViewItem *i, int col, bool ascending) const;
  osl::Move getMove() const {
    return move;
  }
private:
  osl::Move move;
  int value;
};

int MoveListItem::compare(Q3ListViewItem *i, int col, bool ascending) const
{
  if (col == 0)
  {
    osl::Move m2 = ((MoveListItem *)i)->getMove();
    return gpsshogi::gui::Util::compare(getMove(), m2);
  }
  else if (col == 1)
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


class QuiescenceDialog : public QDialog
{
public:
  QuiescenceDialog(const osl::hash::HashKey& key, 
		   const osl::search::SimpleHashTable *table,
		   QWidget *parent = 0, const char *name = 0)
    : QDialog(parent, name) {
    QuiescenceTree *tree = new QuiescenceTree(this);
    tree->showRecord(key, table);
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(tree);
    QPushButton *button = new QPushButton(this);
    button->setText("&OK");
    layout->addWidget(button);
    connect(button, SIGNAL(clicked()), this, SLOT(accept()));
    resize(layout->sizeHint());
  }
};



class SearchMoveTreeItem : public MoveTreeItem
{
public:
  SearchMoveTreeItem(SearchMoveTree *parent, osl::Move m, int v,
		     bool bestMove, int winState,
		     const osl::search::SimpleHashRecord *record)
    : MoveTreeItem(parent, m),
      value(v), bestMove(bestMove), winState(winState), record(record),
      parent_item(0), tree(parent)
  {
    setupText(m, v, record);
  }
  SearchMoveTreeItem(SearchMoveTreeItem *parent, osl::Move m, int v, bool bestMove,
		     int winState,
		     const osl::search::SimpleHashRecord *record)
    : MoveTreeItem(parent, m),
      value(v), bestMove(bestMove), winState(winState), record(record),
      parent_item(parent), tree(parent->tree)
  {
    setupText(m, v, record);
  }
  void setOpen(bool);
  bool isBestMove() const {
    return bestMove;
  }
  void paintCell(QPainter *p, const QColorGroup &cg,
		 int column, int width, int align);
  int compare(Q3ListViewItem *i, int col, bool ascending) const;
  MoveTreeItem *bestChild() const;
  const osl::search::SimpleHashRecord *getRecord() const {
    return record;
  }
private:
  void setupText(osl::Move m, int v,
		 const osl::search::SimpleHashRecord *record) {
    setText(0, Util::moveToString(m));
    setText(1, QString("%1").arg(v));

    if (m.player() == osl::WHITE) // here, turn is BLACK
    {
      setText(2, (record && record->lowerLimit() >= 0) ?
	      QString("%1").arg(record->lowerBound()) :
	      "*");
      setText(3, (record && record->upperLimit() >= 0) ?
	      QString("%1").arg(record->upperBound()) : "*");
      setText(4, record ? QString("%1").arg(record->lowerLimit()) : "*");
      setText(5, record ? QString("%1").arg(record->upperLimit()) : "*"); 
      setText(6, record ? QString("%1").arg(record->nodeCount()) : "");
    }
    else
    {
      setText(2, (record && record->upperLimit() >= 0) ?
	      QString("%1").arg(record->upperBound()) : "*");
      setText(3, (record && record->lowerLimit() >= 0) ?
	      QString("%1").arg(record->lowerBound()) :
	      "*");
      setText(4, record ? QString("%1").arg(record->upperLimit()) : "*");
      setText(5, record ? QString("%1").arg(record->lowerLimit()) : "*");
      setText(6, record ? QString("%1").arg(record->nodeCount()) : "");
    }
  }
  int compareInt(int a, int b) const
  {
    if (a == b)
      return 0;
    else if (a < b)
      return -1;
    else
      return 1;
  }
  void getMovesToCurrent(osl::MoveVector& moves) 
  {
    SearchMoveTreeItem *i = this;
    while (i) {
      moves.push_back(i->getMove());
      i = i->parent_item;
    }
    std::reverse(moves.begin(), moves.end());
  }

  int value;
  bool bestMove;
  int winState;
  const osl::search::SimpleHashRecord *record;
  SearchMoveTreeItem *parent_item;
  SearchMoveTree *tree;
public:
  static const int CHECKMATE_WIN = 0;
  static const int CHECKMATE_LOSE = 1;
  static const int NO_CHECKMATE = 2;
};

void SearchMoveTreeItem::setOpen(bool open)
{
  if (open && depth() >= 32)
  {
    setExpandable(false);
    return;
  }

  if (open && ! childCount() && record)
  {
    if (record->moves().size() == 0)
    {
      setExpandable(false);
    }

    listView()->setUpdatesEnabled(false);
    osl::search::SearchMoveSet::const_range r(record->moves());
    for (osl::search::SearchMoveSet::const_iterator it = r.first;
	 it != r.last; it++)
    {
      if (it->record && it->record->moves().empty() && it->record->nodeCount()
	  && tree->needGeneration()) {
	osl::MoveVector moves;
	getMovesToCurrent(moves);
	moves.push_back(it->getMove());
	fillMoves(it->record, tree->initialState(), moves, tree->getTable());
      }
      if (record->threatmate().maybeThreatmate(it->getMove().player()) &&
	  it->record &&
	  it->record->lowerLimit() == osl::search::SearchTable::CheckmateSpecialDepth &&
	  it->record->bestMove().getMove().isNormal())
	continue;

      int winState = NO_CHECKMATE;
      if (record->lowerLimit() == osl::search::SearchTable::CheckmateSpecialDepth &&
	  record->bestMove().getMove().isNormal() &&
	  it->getMove() == record->bestMove().getMove())
	winState = CHECKMATE_WIN;
      else if (it->record &&
	       it->record->lowerLimit() == osl::search::SearchTable::CheckmateSpecialDepth &&
	       it->record->bestMove().getMove().isNormal())
	winState = CHECKMATE_LOSE;

      SearchMoveTreeItem *item =
	new SearchMoveTreeItem(this,
			       it->getMove(),
			       it->getLogProb(),
			       it->getMove() == record->bestMove().getMove(),
			       winState,
			       it->record);
      if (it->record && it->record->moves().size() > 0)
	item->setExpandable(true);
    }

    listView()->setUpdatesEnabled(true);
  }
  Q3ListViewItem::setOpen(open);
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
    else if (record 
	     && (record->threatmate().maybeThreatmate(osl::BLACK)
		 || record->threatmate().maybeThreatmate(osl::WHITE)))
    {
      bestColor = QColor("purple");
    }
    else if (bestMove)
    {
      bestColor =  QColor("blue");
    }
    colorGroup.setColor(QColorGroup::Text, bestColor);
    Q3ListViewItem::paintCell(p, colorGroup, column, width, align);
  }
  else
    Q3ListViewItem::paintCell(p, cg, column, width, align);
}

int SearchMoveTreeItem::compare(Q3ListViewItem *i, int col, bool ascending) const
{
  if (col == 0 && isBestMove())
    return -1;
  else if (col == 0 && ((SearchMoveTreeItem *)i)->isBestMove())
    return 1;
  else if (col == 2)
  {
    SearchMoveTreeItem *item = (SearchMoveTreeItem *)i;
    if (!record || !item || !item->getRecord())
      return MoveTreeItem::compare(i, col, ascending);
    return compareInt(record->lowerBound(), item->getRecord()->lowerBound());
  }
  else if (col == 3)
  {
    SearchMoveTreeItem *item = (SearchMoveTreeItem *)i;
    if (!record || !item || !item->getRecord())
      return MoveTreeItem::compare(i, col, ascending);
    return compareInt(record->upperBound(), item->getRecord()->upperBound());
  }
  else if (col == 4)
  {
    SearchMoveTreeItem *item = (SearchMoveTreeItem *)i;
    if (!record || !item || !item->getRecord())
      return MoveTreeItem::compare(i, col, ascending);
    return compareInt(record->lowerLimit(), item->getRecord()->lowerLimit());
  }
  else if (col == 5)
  {
    SearchMoveTreeItem *item = (SearchMoveTreeItem *)i;
    if (!record || !item || !item->getRecord())
      return MoveTreeItem::compare(i, col, ascending);
    return compareInt(record->upperLimit(), item->getRecord()->upperLimit());
  }
  else
    return MoveTreeItem::compare(i, col, ascending);
}

SearchMoveTree::SearchMoveTree(QWidget *parent, const char *name)
  : MoveTree(parent, name), need_move_generation(false)
{
  addColumn("Move");
  addColumn("Probability");
  addColumn("Lower Bound");
  addColumn("Upper Bound");
  addColumn("Lower Limit");
  addColumn("Upper Limit");
  addColumn("Node Count");
  for (int i = 1; i < columns(); i++)
  {
    setColumnAlignment(i, Qt::AlignRight);
    setColumnWidth(i, columnWidth(i) / 2);
  }
}

void SearchMoveTree::addRecord(const osl::state::SimpleState& state,
			       const osl::search::SimpleHashTable *t,
			       const osl::search::SimpleHashRecord *record,
			       const osl::game_playing::SearchPlayer *p)
{
  initial_state = state;
  table = t;
  player = p;
  clear();
  addItem(record);
}

void SearchMoveTree::addItem(const osl::search::SimpleHashRecord *record)
{
  if (needGeneration() && record->moves().empty())
    fillMoves(record, initial_state, *table, osl::MoveStack());

  osl::search::SearchMoveSet::const_range r(record->moves());
  for (osl::search::SearchMoveSet::const_iterator it = r.first;
       it != r.last; it++)
  {
    int winState = SearchMoveTreeItem::NO_CHECKMATE;
    if (record->lowerLimit() == osl::search::SearchTable::CheckmateSpecialDepth &&
	record->bestMove().getMove().isNormal() &&
	it->getMove() == record->bestMove().getMove())
      winState = SearchMoveTreeItem::CHECKMATE_WIN;
    else if (it->record &&
	     it->record->lowerLimit() == osl::search::SearchTable::CheckmateSpecialDepth &&
	     it->record->bestMove().getMove().isPass())
      winState = SearchMoveTreeItem::CHECKMATE_LOSE;

    Q3ListViewItem *item =
      new SearchMoveTreeItem(this,
			     it->getMove(),
			     it->getLogProb(),
			     it->getMove() == record->bestMove().getMove(),
			     winState,
			     it->record);
    if (it->record && it->record->moves().empty())
      fillMoves(it->record, initial_state, it->getMove(), *table);
    if (it->record && it->record->moves().size() > 0)
      item->setExpandable(true);
  }
}

void SearchMoveTree::showQuiescenceRecord()
{
  SearchMoveTreeItem *item = (SearchMoveTreeItem *) selectedItem();
  if (!item)
    return;

  osl::stl::vector<osl::Move> moves;
  for (; item; item = (SearchMoveTreeItem *)item->parent())
  {
    moves.push_back(item->getMove());
  }
  osl::state::HashEffectState newState(initial_state);
  for (int i = moves.size() - 1; i >= 0; i--)
  {
    if (moves[i].isInvalid())
      break;
    osl::ApplyMoveOfTurn::doMove(newState, moves[i]);
  }
  QuiescenceDialog *dialog = new QuiescenceDialog(newState.getHash(),
						  table,
						  this);
  dialog->exec();
}

void SearchMoveTree::showRecord()
{
  SearchMoveTreeItem *item = (SearchMoveTreeItem *) selectedItem();
  if (!item || !item->getRecord())
    return;

  std::ostringstream oss(std::ostringstream::out);
  const osl::search::SimpleHashRecord& record = *item->getRecord();
  record.dump(oss);
  const std::string& srecord = oss.str();
  QMessageBox::information(this, "SimpleHashRecord Dump",
			   QString(srecord.c_str()), QMessageBox::Ok);
}

void SearchMoveTree::showHistoryMoves()
{
  QDialog *dialog = new QDialog(this);

  osl::state::NumEffectState state(initial_state);
  {
    SearchMoveTreeItem *item = (SearchMoveTreeItem *) selectedItem();
    if (!item)
      return;
    osl::stl::vector<osl::Move> moves;
    for (; item; item = (SearchMoveTreeItem *)item->parent())
    {
      moves.push_back(item->getMove());
    }
    for (int i = moves.size() - 1; i >= 0; i--)
    {
      if (moves[i].isInvalid())
	break;
      osl::ApplyMoveOfTurn::doMove(state, moves[i]);
    }
  }

  osl::container::MoveLogProbVector v;
  player->historyTable().getMoves(state, v);
  MoveTree *tree = new MoveTree(dialog);
  tree->addColumn("Move");
  tree->addColumn("Probability");
  for (size_t i = 0; i < v.size(); i++)
  {
    new MoveTreeItem(tree, v[i].getMove(),
		     gpsshogi::gui::Util::moveToString(v[i].getMove()),
		     QString("%1").arg(v[i].getLogProb()));
  }
  QVBoxLayout *layout = new QVBoxLayout(dialog);
  layout->addWidget(tree);
  QPushButton *button = new QPushButton(dialog);
  button->setText("&OK");
  layout->addWidget(button);
  connect(button, SIGNAL(clicked()), dialog, SLOT(accept()));
  dialog->resize(layout->sizeHint());

  dialog->exec();
}

void SearchMoveTree::showSubtree()
{
  SearchMoveTreeItem *item = (SearchMoveTreeItem *) selectedItem();
  if (!item)
    return;

  osl::stl::vector<osl::Move> moves;
  for (; item; item = (SearchMoveTreeItem *)item->parent())
  {
    moves.push_back(item->getMove());
  }

  osl::game_playing::GameState gameState(initial_state);
  for (int i = (int)moves.size() - 1; i >= 0; i--)
  {
    if (moves[i].isInvalid())
      break;
    gameState.pushMove(moves[i]);
  }

  const osl::HashKey& key = gameState.state().getHash();
  const osl::search::SimpleHashRecord *record = table->find(key);

  if (!record)
    return;

  QDialog *dialog = new QDialog(this);
  SearchMoveTree *tree = new SearchMoveTree(dialog);
  tree->addRecord(gameState.state(), table, record, player);
  QVBoxLayout *layout = new QVBoxLayout(dialog);
  layout->addWidget(tree);
  QPushButton *button = new QPushButton(dialog);
  button->setText("&OK");
  layout->addWidget(button);
  connect(button, SIGNAL(clicked()), dialog, SLOT(accept()));
  dialog->exec();
}

void SearchMoveTree::showContextMenu(Q3PopupMenu * contextMenu)
{
  contextMenu->insertSeparator();
  Q3Action *showQRecordAction = new Q3Action("Show Quiescence Record", 0,
					     contextMenu);
  showQRecordAction->addTo(contextMenu);
  connect(showQRecordAction, SIGNAL(activated()),
	  this, SLOT(showQuiescenceRecord()));

  Q3Action *showHistoryAction = new Q3Action("Show History Moves", 0,
					     contextMenu);
  showHistoryAction->addTo(contextMenu);
  connect(showHistoryAction, SIGNAL(activated()),
	  this, SLOT(showHistoryMoves()));

  Q3Action *showTreeAction = new Q3Action("Show This Subtree", 0,
					  contextMenu);
  showTreeAction->addTo(contextMenu);
  connect(showTreeAction, SIGNAL(activated()),
	  this, SLOT(showSubtree()));

  contextMenu->insertSeparator();
  Q3Action *showRecordAction = new Q3Action("Dump Record Data", 0,
					    contextMenu);
  showRecordAction->addTo(contextMenu);
  connect(showRecordAction, SIGNAL(activated()),
	  this, SLOT(showRecord()));
}



class SearchThread : public QThread
{
public:
  SearchThread(osl::game_playing::SearchPlayer& player,
	       const osl::game_playing::GameState& gameState, const int time)
    : player(player), gameState(gameState), time(time) {
  }
  virtual void run() {
    player.searchWithSecondsForThisMove(gameState, time);
  }
private:
  osl::game_playing::SearchPlayer& player;
  const osl::game_playing::GameState& gameState;
  const int time;
};

AnalysisViewer::AnalysisViewer(QWidget *parent, const char *name)
  : BoardAndListTabChild(parent, name),
    record(0),
    algorithm(PROGRESS_MTDF),
    algorithmIndex(0),
    depthLimit(SearchDialogImpl::DEFAULT_NODE_DEPTH_LIMIT),
    initialDepthLimit(SearchDialogImpl::DEFAULT_NODE_INITIAL_DEPTH_LIMIT),
    deepningStep(SearchDialogImpl::DEFAULT_NODE_DEEPNING_STEP),
    nodeLimit(SearchDialogImpl::DEFAULT_NODE_LIMIT),
    tableSizeLimit(SearchDialogImpl::DEFAULT_TABLE_SIZE_LIMIT),
    tableRecordLimit(SearchDialogImpl::DEFAULT_TABLE_RECORD_LIMIT),
    checkmateNodeLimit(SearchDialogImpl::DEFAULT_CHECKMATE_NODE_LIMIT),
    searchTime(SearchDialogImpl::DEFAULT_TIME)
{
  moveTree = new SearchMoveTree(this);

  moveList = new Q3ListView(this);
  moveList->addColumn("Move");
  moveList->addColumn("Value");
  moveList->addColumn("Principal Variation");
  moveList->setColumnAlignment(1, Qt::AlignRight);

  QVBoxLayout *moveLayout = new QVBoxLayout;
  moveLayout->addWidget(moveTree);
  moveLayout->addWidget(moveList);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);
  mainLayout->addLayout(moveLayout);

  connect(moveList, SIGNAL(doubleClicked(Q3ListViewItem *, const QPoint&, int)),
	  this, SLOT(openMoves(Q3ListViewItem *)));
  connect(board, SIGNAL(statusChanged()),
	  this, SLOT(notifyState()));

  init();
}

QSize AnalysisViewer::sizeHint() const
{
  return moveTree->sizeHint();
}

bool AnalysisViewer::analyze(const osl::state::SimpleState& s,
			     const osl::stl::vector<osl::Move> &moves)
{
  QStringList strList;
  strList
#ifdef USE_EACH_PLAYER_PROGRESS_PLAYER
    << EACH_PROGRESS_MTDF
#endif
    << PROGRESS_MTDF
    << PLAIN_MTDF
#ifdef USE_EACH_PLAYER_PROGRESS_PLAYER
    << EACH_PROGRESS_ALPHA_BETA
#endif
    << PROGRESS_ALPHA_BETA
    << PLAIN_ALPHA_BETA;
  boost::scoped_ptr<SearchDialogImpl>
    dialog(new SearchDialogImpl(&strList,
				algorithmIndex,
				depthLimit,
				initialDepthLimit,
				deepningStep,
				nodeLimit,
				tableSizeLimit,
				tableRecordLimit,
				checkmateNodeLimit,
				searchTime));
  int result = dialog->exec();
  if (result != QDialog::Accepted)
  {
    return false;
  }
  saveSearchValue(*dialog);
  return analyzeWithSavedValue(s, moves);
}

bool AnalysisViewer::analyzeWithSavedValue(const osl::state::SimpleState& s,
					   const osl::stl::vector<osl::Move> &moves)
{
  moveList->clear();
  moveTree->clear();
  initialState = s;
  osl::game_playing::GameState gameState(s);
  for (int i = 0; i < (int)moves.size(); i++)
  {
    if (moves[i].isInvalid())
      break;
    gameState.pushMove(moves[i]);
    osl::ApplyMoveOfTurn::doMove(initialState, moves[i]);
  }
  board->setState(initialState);

#ifdef USE_EACH_PLAYER_PROGRESS_PLAYER
  if (algorithm == EACH_PROGRESS_MTDF)
  {
    player.reset(new osl::game_playing::EachPlayerProgressMtdfPlayer());
  }
  else 
#endif
    if (algorithm == PROGRESS_MTDF)
  {
    player.reset(new osl::game_playing::ProgressMtdfPlayer());
  }
  else if (algorithm == PLAIN_MTDF)
  {
    player.reset(new osl::game_playing::PlainMtdfPlayer());
  }
#ifdef USE_EACH_PLAYER_PROGRESS_PLAYER
  else if (algorithm == EACH_PROGRESS_ALPHA_BETA)
  {
    player.reset(new osl::game_playing::EachPlayerProgressAlphaBetaPlayer());
  }
#endif
  else if (algorithm == PROGRESS_ALPHA_BETA)
  {
    player.reset(new osl::game_playing::AlphaBeta2Player());
  }
  else if (algorithm == PLAIN_ALPHA_BETA)
  {
    player.reset(new osl::game_playing::PlainAlphaBetaPlayer());
  }
  else
  {
    abort(); // shouldn't happen;
  }
  player->setVerbose(true);
  player->setCopyHistoryTable(true);
  player->setDepthLimit(depthLimit,
			initialDepthLimit,
			deepningStep);
  player->setNodeLimit(nodeLimit);
  player->setTotalCheckmateLimit(checkmateNodeLimit);
  player->setTableLimit(tableSizeLimit,
			tableRecordLimit);
  player->setNextIterationCoefficient(1);
  const int time = searchTime;
#ifdef OSL_NOTHREADS
  player->searchWithSecondsForThisMove(gameState, time);
#else
  SearchThread thread(*player, gameState, time);
  thread.start();
  Q3ProgressDialog progress("Searching...", "Abort Search", time*4,
			    this, 0, true);
  for (int i = 0; i < time*4; i++)
  {
    timespec rq = { 0, 250000000 }, rm;
    while (nanosleep(&rq, &rm) == -1) 
      rq = rm;
    progress.setProgress(i);
    qApp->processEvents();

    if (progress.wasCanceled())
    {
      player->stopSearchNow();
      thread.wait();
      progress.setProgress(time);
      break;
    }
#if QT_VERSION >= 0x040000
    if (thread.isFinished())
      break;
#else
    if (thread.finished())
      break;
#endif
  }

  thread.wait();
  progress.setProgress(time*4);
#endif
  const osl::search::SimpleHashTable& table = *player->table();
  const osl::HashKey& key = gameState.state().getHash();
  record = table.find(key);

  const bool need_move_generation 
    = dynamic_cast<osl::game_playing::AlphaBeta2Player*>(player.get());
  if (record)
  {
    if (need_move_generation)
      ((SearchMoveTree *)moveTree)->setNeedGeneration();
    ((SearchMoveTree *)moveTree)->addRecord(initialState, &table, record,
					    player.get());
  }
  bestMoves(gameState.state(), need_move_generation, table, record);

  return true;
}

void AnalysisViewer::saveSearchValue(const SearchDialogImpl& dialog)
{
  algorithm = dialog.searchPlayerComboBox->currentText();
  algorithmIndex = dialog.searchPlayerComboBox->currentItem();
  depthLimit = dialog.depthLimitBox->value();
  initialDepthLimit = dialog.initialDepthLimitBox->value();
  deepningStep = dialog.deepningStepBox->value();
  nodeLimit = dialog.nodeLimitBox->value();
  tableSizeLimit = dialog.tableSizeLimitBox->value();
  tableRecordLimit = dialog.tableRecordLimitBox->value();
  checkmateNodeLimit = dialog.checkmateNodeLimitBox->value();
  searchTime = dialog.searchTimeBox->value();
}

void AnalysisViewer::bestMoves(const osl::HashEffectState& state, 
			       bool need_move_generation,
			       const osl::search::SimpleHashTable& table,
			       const osl::search::SimpleHashRecord *record)
{
  if (need_move_generation) {
    const osl::HashKey key = state.getHash();
    osl::MoveVector moves;
    osl::LegalMoves::generate(state, moves);
    for (osl::MoveVector::const_iterator p=moves.begin();
	 p!=moves.end(); ++p) {
      if (table.find(key.newHashWithMove(*p))) {
	osl::MoveVector pv;
	const osl::HashKey new_hash = key.newHashWithMove(*p);
	table.getPV(new_hash, pv);
	QString best_moves;
	for (size_t i=0; i<pv.size(); ++i) {
	  if (best_moves != "")
	    best_moves.append(", ");
	  best_moves.append(gpsshogi::gui::Util::moveToString(pv[i]));
	}
	const int value = getRecordValue(table.find(new_hash), 
					 p->player());
	new MoveListItem(moveList, *p, value, best_moves);
      }
    }
    return;
  }
  moveList->clear();
  const osl::Player turn = state.getTurn();
  osl::search::SearchMoveSet::const_range r(record->moves());
  for (osl::search::SearchMoveSet::const_iterator it = r.first;
       it != r.last; it++)
  {
    if (! it->getMove().isNormal())
      continue;
    const bool is_best = (it->getMove() == record->bestMove().getMove());
    const int value = getRecordValue(it->record, turn);
    QString best_moves = "";
    osl::search::analyzer::RecordSet dejavu;
    getBestMoves(it->record, dejavu, value, is_best, best_moves);
    new MoveListItem(moveList, it->getMove(), value, best_moves);
  }
}

int AnalysisViewer::getRecordValue(const osl::search::SimpleHashRecord *r,
				   osl::Player turn)
{
  if (r && r->hasUpperBound(0))
      return r->upperBound();
  int value = osl::search::FixedEval::minusInfty(turn)*2;
  if (r && r->hasLowerBound(0))
      value += r->lowerBound();
  return value;
}

void AnalysisViewer::getBestMoves(const osl::search::SimpleHashRecord *record,
				  osl::search::analyzer::RecordSet& dejavu,
				  int value, bool is_lower, QString& current)
{
  if (! record)
    return;
  osl::Move best_move;
  const osl::search::SimpleHashRecord *next_record = 0;
  {
    osl::search::SearchMoveSet::const_range r(record->moves());
    for (osl::search::SearchMoveSet::const_iterator it = r.first;
	 it != r.last; it++)
    {
      if (! it->record)
	continue;
      const int v = 
	is_lower ? it->record->lowerBound() : it->record->upperBound();
      if (v == value)		// select next move based on its'value
      {
	best_move = it->getMove();
	next_record = it->record;
	if (best_move == record->bestMove().getMove())
	  break; // prefer bestMove if multiple moves have the same value
      }
    }
  }
  if (best_move.isInvalid())
    return;
  if (current != "")
    current.append(", ");
  current.append(gpsshogi::gui::Util::moveToString(best_move));
  if (dejavu.find(record) != dejavu.end())
    return;
  dejavu.insert(record);
  getBestMoves(next_record, dejavu, value, !is_lower, current);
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

void AnalysisViewer::openMoves(Q3ListViewItem *i)
{
  SearchMoveTreeItem *item = (SearchMoveTreeItem *)i;
  if (!item)
    return;

  osl::Move move = item->getMove();

  for (SearchMoveTreeItem *child = (SearchMoveTreeItem *)moveTree->firstChild();
       child; child = (SearchMoveTreeItem *)child->nextSibling())
  {
    if (child->getMove() == move)
    {
      moveTree->setSelected(child, true);
      moveTree->expandBest();
      moveTree->ensureItemVisible(child);
      return;
    }
  }
}

QWidget *AnalysisViewer::moveGenerateDialog()
{
  MoveGeneratorDialog *dialog
    = (MoveGeneratorDialog *)BoardAndListTabChild::moveGenerateDialog();

  if (dialog)
    connect(this, SIGNAL(statusChanged(const osl::state::SimpleState &,
				       const osl::stl::vector<osl::Move> &,
				       int, osl::Move)),
	    dialog, SLOT(setStatus(const osl::state::SimpleState &,
				   const osl::stl::vector<osl::Move> &,
				   int, osl::Move)));
  return dialog;
}

int AnalysisViewer::getLimit()
{
  const osl::search::SimpleHashRecord *record = selectedRecord();
  if (record)
  {
    return ((record->lowerLimit() > record->upperLimit()) 
	    ? record->lowerLimit() : record->upperLimit());
  }
  else
    return 1000;
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
