#include "analysisViewer.h"
#include "searchdialog.h"

#include "osl/search/mtdf.h"
#include "osl/search/mtdf.tcc"
#include "osl/search/nullWindowSearch.tcc"
#include "osl/search/simpleHashTable.h"
#include "osl/search/simpleHashRecord.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/eval/compositEval.h"
#include "osl/apply_move/applyMove.h"
#include "osl/move_generator/allMoves.h"
#include "osl/game_playing/mtdfPlayer.h"
#include "osl/game_playing/gameState.h"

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

AnalysisViewer::AnalysisViewer(QWidget *parent, const char *name)
  : TabChild(parent, name)
{
  board = new gpsshogi::gui::Board(osl::state::SimpleState(osl::HIRATE), this);

  moveTree = new QListView(this);
  moveTree->addColumn("Move");
  moveTree->addColumn("Probability");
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

void AnalysisViewer::addItem(QListViewItem *parent,
			     const osl::search::SimpleHashRecord *record)
{
  if (!record || record->bestMove.getMove().isPass())
    return;

  QListViewItem *item;

  if (!parent)
  {
    item = new QListViewItem(moveTree,
			     "! " +
			     Util::moveToString(record->bestMove.getMove()),
			     QString("%1").arg(record->bestMove.getLogProb()));
  }
  else
  {
    item = new QListViewItem(parent,
			     "! " +
			     Util::moveToString(record->bestMove.getMove()),
			     QString("%1").arg(record->bestMove.getLogProb()));
  }

  if (record->bestMove.record)
  {
    addItem(item, record->bestMove.record);
  }

  for (osl::search::SearchMoveSet::const_iterator it
	 = record->moves.begin();
       it != record->moves.end(); it++)
    {
      if (parent)
	item = new QListViewItem(parent,
				 Util::moveToString(it->getMove()),
				 QString("%1").arg(it->getLogProb()));
      else
	item = new QListViewItem(moveTree,
				 Util::moveToString(it->getMove()),
				 QString("%1").arg(it->getLogProb()));
      addItem(item, it->record);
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
  osl::game_playing::CompositMtdfPlayer player;
  //player.resetRecorder(recorder);
  //player->setVerbose();
  player.setDepthLimit(dialog->depthLimitBox->value(),
		       dialog->initialDepthLimitBox->value(),
		       dialog->deepningStepBox->value());
  player.setNodeLimit(dialog->nodeLimitBox->value());
  player.setTableLimit(dialog->tableSizeLimitBox->value(),
		       dialog->tableRecordLimitBox->value());
  osl::game_playing::GameState gameState(s);
  const osl::Move bestMove =
    player.searchWithSecondsForThisMove(gameState,
					dialog->searchTimeBox->value());

  const osl::search::SimpleHashTable& table = *player.table();
  const osl::HashKey& key = gameState.state().getHash();
  const osl::search::SimpleHashRecord *record = table.find(key);

  moveTree->clear();
  
  if (record)
  {
    addItem(NULL, record);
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
