#include "checkmateViewer.h"
#include "gpsshogi/gui/util.h"
#include <qmessagebox.h>

CheckmateViewer::CheckmateViewer(QWidget *parent, const char *name)
  : QListView(parent, name)
{
  searcher = new searcher_t(20000000, false);
  setRootIsDecorated(true);
  addColumn("Move");
}

CheckmateViewer::~CheckmateViewer()
{
  delete searcher;
}

// This method assumes that record is in attacking state
void CheckmateViewer::addItem(QListViewItem *parent,
			      const osl::CheckHashRecord *record)
{
  QListViewItem *item;
  
  if (parent)
    item = new QListViewItem(parent,
			     gpsshogi::gui::Util::moveToString(record->bestMove->move));
  else
    item = new QListViewItem(this,
			     gpsshogi::gui::Util::moveToString(record->bestMove->move));

  if (!record->bestMove)
    return;
  const osl::CheckHashRecord *defenseRecord = record->bestMove->record;
  if (!defenseRecord)
    return;

  for (osl::checkmate::CheckMoveList::const_iterator i = defenseRecord->moves.begin();
       i != defenseRecord->moves.end(); i++)
  {
    QListViewItem *newItem = new QListViewItem(item, gpsshogi::gui::Util::moveToString(i->move));
    if (i->record)
      addItem(newItem, i->record);
  }
}

void CheckmateViewer::analyze(const osl::state::SimpleState &sstate)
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
			   (win ? QString("Checkmate ").append(gpsshogi::gui::Util::moveToString(checkmateMove)) : QString("No Checkmate")));

}
