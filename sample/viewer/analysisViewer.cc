#include "analysisViewer.h"

#include "osl/search/mtdf.h"
#include "osl/search/mtdf.tcc"
#include "osl/search/nullWindowSearch.tcc"
#include "osl/search/simpleHashTable.h"
#include "osl/search/simpleHashRecord.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/eval/compositEval.h"
#include "osl/apply_move/applyMove.h"
#include "osl/move_generator/allMoves.h"

#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"

#include <qlayout.h>
#include <qlistview.h>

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
  : TabChild(parent, name), tableSize(5000000),
    hashLimit(-5), searchLimit(2000)
{
  board = new gpsshogi::gui::Board(osl::state::SimpleState(osl::HIRATE), this);

  bestList = new QListView(this);
  bestList->addColumn("Move");
  bestList->addColumn("Probability");
  bestList->addColumn("Lower Bound");
  bestList->addColumn("Upper Bound");
  bestList->addColumn("Value");
  bestList->setSorting(-1);

  moveList = new QListView(this);
  moveList->addColumn("Move");
  moveList->addColumn("Value");

  QVBoxLayout *moveLayout = new QVBoxLayout;
  moveLayout->addWidget(bestList);
  moveLayout->addWidget(moveList);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);
  mainLayout->addLayout(moveLayout);
}

QSize AnalysisViewer::sizeHint() const
{
  return bestList->sizeHint();
}

typedef osl::search::MTDF<osl::eval::CompositEval,
			  osl::category::StandardMoveGenerator,
			  osl::search::SimpleHashTable,
			  osl::search::NullRecorder,
			  osl::search::RealizationProbability> Mtdf;

void AnalysisViewer::analyze(const osl::state::SimpleState& s)
{
  board->setState(s);
  state = s;
  osl::search::SimpleHashTable table(tableSize, hashLimit, false);
  osl::state::HashEffectState hState(state);
  osl::search::NullRecorder recorder;
  Mtdf mtdfSearcher(hState, table, recorder);

  osl::Move bestMove = mtdfSearcher.computeBestMoveIteratively(searchLimit);
  const osl::search::SimpleHashRecord *record = table.find(hState.getHash());
  osl::state::HashEffectState tmpState(hState);

  osl::vector<std::pair<const osl::search::SimpleHashRecord *, int> > records;
  while (record && !record->bestMove.getMove().isPass())
  {
    osl::eval::CompositEval eval(tmpState);
    osl::ApplyMoveOfTurn::doMove(tmpState, record->bestMove.getMove());
    records.push_back(std::pair<const osl::search::SimpleHashRecord *, int>(record, eval.value()));
    record = table.find(tmpState.getHash());
  }

  bestList->clear();
  // We need to add items in reverse order because QListView shows them
  // in reverse order.
  while (!records.empty())
  {
    // FIXME Need to flip lower and upper bound depending on the
    // turns
    const osl::search::SimpleHashRecord *record = records.back().first;
    const int evalValue = records.back().second;
    new QListViewItem(bestList,
		      gpsshogi::gui::Util::moveToString(record->bestMove.getMove()),
		      QString("%1").arg(record->bestMove.getLogProb()),
		      QString("%1").arg(record->lowerBound),
		      QString("%1").arg(record->upperBound),
		      QString("%1").arg(evalValue));
    records.pop_back();
  }
  bestMoves(table, hState);
}

// FIXME show only top moves
void AnalysisViewer::bestMoves(osl::search::SimpleHashTable& table,
			       osl::state::HashEffectState& hState)
{
  osl::MoveVector moves;
  osl::move_action::Store store(moves);
  osl::move_generator::AllMoves<osl::NumEffectState, osl::move_action::Store>::
    generateMoves(state.getTurn(), hState, store);

  for (unsigned int i = 0; i < moves.size(); i++)
  {
    osl::state::HashEffectState state(hState);
    osl::ApplyMoveOfTurn::doMove(state, moves[i]);
    new MoveListItem(moveList, moves[i], getLeafValue(table, state));
  }
}

int AnalysisViewer::getLeafValue(osl::search::SimpleHashTable& table,
				 osl::state::HashEffectState& hState)
{
  osl::state::HashEffectState state(hState);
  osl::search::SimpleHashRecord *prevRecord = 0;
  for (osl::search::SimpleHashRecord *record = table.find(state.getHash());
       record && !record->bestMove.getMove().isPass();)
  {
    osl::ApplyMoveOfTurn::doMove(state, record->bestMove.getMove());
    prevRecord = record;
    record = table.find(state.getHash());
  }
  if (prevRecord)
  {
    return prevRecord->qrecord.lower_bound;
  }
  else
  {
    osl::eval::CompositEval eval(state);
    return eval.value();
  }
}
