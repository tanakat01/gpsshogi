#include "quiescenceViewer.h"
#include "moveTree.h"

#include "gpsshogi/gui/board.h"
#include "gpsshogi/gui/util.h"

#include "osl/eval/pieceEval.h"
#include "osl/search/quiescenceSearch.h"
#include "osl/search/quiescenceSearch.tcc"
#include "osl/apply_move/applyMove.h"

#include <qlayout.h>

QuiescenceViewer::QuiescenceViewer(QWidget *parent, const char *name)
  : BoardAndListTabChild(parent, name)
{
  moveTree = new MoveTree(this);
  moveTree->addColumn("Move");
  moveTree->addColumn("Lower Bound");
  moveTree->addColumn("Upper Bound");
  moveTree->addColumn("Lower Limit");
  moveTree->addColumn("Upper Limit");

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);
  mainLayout->addWidget(moveTree);
  moveTree->setRootIsDecorated(true);

  connect(moveTree, SIGNAL(clicked(QListViewItem *, const QPoint&, int)),
	  this, SLOT(updateBoardSlot(QListViewItem *)));
  connect(moveTree, SIGNAL(returnPressed(QListViewItem *)),
	  this, SLOT(updateBoardSlot(QListViewItem *)));
  board->setManualMovement(false);
}

void QuiescenceViewer::analyze(const osl::state::SimpleState& s,
			       const osl::stl::vector<osl::Move>& moves)
{
  moveTree->clear();
  initialState = s;
  for (size_t i = 0; i < moves.size(); i++)
  {
    osl::ApplyMoveOfTurn::doMove(initialState, moves[i]);
  }
  board->setState(initialState);
  typedef osl::search::QuiescenceSearch<osl::state::HashEffectState,osl::eval::PieceEval> qsearch_t;

  osl::state::HashEffectState state(initialState);
  osl::eval::PieceEval ev(state);
  osl::search::SimpleHashTable table(100000, -4, false);
  qsearch_t qs(state, table);
  const osl::Move last_move = (moves.size() > 0) ? moves[moves.size() - 1] : osl::Move::PASS();

  qs.search(state.getTurn(), ev, last_move);

  const osl::hash::HashKey& key = state.getHash();
  const osl::search::SimpleHashRecord *record = table.find(key);
  addItem(0, key, &table, record);
}

void QuiescenceViewer::addItem(MoveTreeItem *parent,
			       const osl::hash::HashKey& key,
			       const osl::search::SimpleHashTable *table,
			       const osl::search::SimpleHashRecord *record)
{
  if (!record)
    return;

  const osl::search::QuiescenceRecord& qrecord = record->qrecord;
  for (size_t i = 0; i < qrecord.moves.size(); i++)
  {
    MoveTreeItem *item;
    const osl::Move move = qrecord.moves[i];
    const osl::hash::HashKey newKey = key.newHashWithMove(move);
    const osl::search::SimpleHashRecord *newRecord = table->find(newKey);
    if (parent)
      item = new MoveTreeItem(parent, move,
			      gpsshogi::gui::Util::moveToString(move),
			      (newRecord && newRecord->qrecord.lower_depth >= 0) ?
			      QString("%1").arg(newRecord->qrecord.lower_bound) :
			      "*",
			      (newRecord && qrecord.upper_depth >= 0) ?
			      QString("%1").arg(newRecord->qrecord.upper_bound) :
			      "*",
			      newRecord ? QString("%1").arg(newRecord->qrecord.lower_depth) : "*",
			      newRecord ? QString("%1").arg(newRecord->qrecord.upper_depth) : "*");
    else
      item = new MoveTreeItem(moveTree, move,
			      gpsshogi::gui::Util::moveToString(move),
			      (newRecord && newRecord->qrecord.lower_depth >= 0) ?
			      QString("%1").arg(newRecord->qrecord.lower_bound) :
			      "*",
			      (newRecord && qrecord.upper_depth >= 0) ?
			      QString("%1").arg(newRecord->qrecord.upper_bound) :
			      "*",
			      newRecord ? QString("%1").arg(newRecord->qrecord.lower_depth) : "*",
			      newRecord ? QString("%1").arg(newRecord->qrecord.upper_depth) : "*");
    addItem(item, newKey, table, newRecord);
  }
}
