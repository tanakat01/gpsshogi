#include "ntesukiViewer.h"
#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"
#include "osl/apply_move/applyMove.h"

#include <qmessagebox.h>
#include <qlayout.h>
#include <qstring.h>

using gpsshogi::gui::Util;

/* ======================================================================
 * NtesukiMoveItem
 */
class NtesukiMoveItem : public QListViewItem
{
public:
  osl::MoveVector moves;

  NtesukiMoveItem(QListView *parent, QString text, const osl::MoveVector moves) :
    QListViewItem(parent, text), moves(moves)
  {}
  NtesukiMoveItem(QListViewItem *parent, QString text, const osl::MoveVector moves) :
    QListViewItem(parent, text), moves(moves)
  {}
};

/* ======================================================================
 * NtesukiMoveViewer
 * -- the tree of moves
 */
NtesukiMoveViewer::NtesukiMoveViewer(QWidget *parent, const char *name)
  : QListView(parent, name)
{
  setRootIsDecorated(true);
  addColumn("Move");
}

NtesukiMoveViewer::~NtesukiMoveViewer()
{
}

void NtesukiMoveViewer::addItem(NtesukiMoveItem *parent,
				const osl::ntesuki::PdNtesukiTable& table,
				osl::hash::HashKey key,
				const osl::MoveVector moves_to_here)
{
  // *me* is an attack node
  // *child* is a defender node
  // so our *grand children* are attack nodes
  const osl::ntesuki::PdNtesukiRecord *record
    = table.find(key, osl::Position::STAND());
  assert(record);
  assert(record->bestMove != osl::Move::PASS());

  osl::MoveVector moves1(moves_to_here);
  moves1.push_back(record->bestMove);
  if (record->bestMove == osl::Move::PASS())
  {
    QMessageBox::information(this, "???",
			     QString("best move is a pass for attack?"));
    new NtesukiMoveItem(parent,
			Util::moveToString(record->bestMove)
			.append(QString(", ???")),
			moves1);    return;
    return;
  }
  
  osl::hash::HashKey key_child = key.newHashWithMove(record->bestMove);
  const osl::ntesuki::PdNtesukiRecord *record_child = table.find(key_child, osl::Position::STAND());
  if (!record_child)
  {
    QMessageBox::information(this, "???",
			     QString("record child not found"));
    new NtesukiMoveItem(parent,
			Util::moveToString(record->bestMove)
			.append(QString(", ???")),
			moves1);    return;
  }
  assert(record_child);

  int ntesuki = 0;
  for (;
       !((*record_child)[ntesuki].isCheckmateSuccess());
       ++ntesuki)
  {}

  bool isCheckmate = (0 == ntesuki);
  osl::MoveVector moves = isCheckmate ?
    record_child->moves_checkmate :
    record_child->moves_ntesuki;

  NtesukiMoveItem *item = NULL;
  if (parent)
    item =  new NtesukiMoveItem(parent,
				Util::moveToString(record->bestMove)
				.prepend("A ")
				.append(QString(", n=%1").arg(ntesuki)),
				moves1);
  else
    item =  new NtesukiMoveItem(this,
				Util::moveToString(record->bestMove)
				.prepend("A ")
				.append(QString(", n=%1").arg(ntesuki)),
				moves1);

  for (size_t i = 0; i < moves.size(); ++i)
  {
    osl::Move m = moves[i];
    osl::hash::HashKey key_grandchild = key_child.newHashWithMove(m);
    const osl::ntesuki::PdNtesukiRecord *record_grandchild
      = table.find(key_grandchild, osl::Position::STAND());
    assert(record_grandchild);

    int n = 0;
    for (;
	 !((*record_child)[n].isCheckmateSuccess());
	 ++n)
    {}
    moves1.push_back(m);
    NtesukiMoveItem *newItem = new NtesukiMoveItem(item,
						   Util::moveToString(m)
						   .prepend("D")
						   .append(QString(", n=%1").arg(n)),
						   moves1);
    addItem(newItem, table, key_grandchild, moves1);
    moves1.pop_back();
  }
}

bool NtesukiMoveViewer::analyze(const osl::state::SimpleState &sstate)
{
  clear();
  int limit = 10000000;
  osl::state::HashEffectState state(sstate);
  // if searching for non-turn player, call state.changeTurn here.
  searcher_t searcher(state, 1000000, false, 3);
  int ntesukiNum = searcher.searchSlow(state.getTurn(), limit);
  const bool win = (ntesukiNum != -1);

  if (win)
  {
    const osl::ntesuki::PdNtesukiTable& table = searcher.getTable();
    addItem(NULL, table, state.getHash(), osl::MoveVector());
  }

  QMessageBox::information(this, "Ntesuki State",
			   (win ? QString("%1 tesuki").arg(ntesukiNum) : QString("No Ntesuki")));

  return win;
}

/* ======================================================================
 * NtesukiViewer
 *  the viewer, with the board on the left and the tree on the right
 */
NtesukiViewer::NtesukiViewer(QWidget *parent, const char *name)
  : TabChild(parent, name), initialState(osl::HIRATE)
{
  board = new gpsshogi::gui::Board(initialState, this);
  moveViewer = new NtesukiMoveViewer(this);
  board->setManualMovement(false);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);
  mainLayout->addWidget(moveViewer);

  connect(moveViewer, SIGNAL(clicked(QListViewItem*)),
	  this, SLOT(setStateFromListItem(QListViewItem*)));
}

void NtesukiViewer::toInitialState()
{
  board->setState(initialState);
}

bool NtesukiViewer::analyze(const osl::state::SimpleState &state)
{
  initialState = state;
  board->setState(initialState);
  return moveViewer->analyze(state);
}

void NtesukiViewer::
setStateFromListItem(QListViewItem* item)
{
  if (NULL == item) return;
  osl::state::SimpleState state = initialState;
  
  const osl::MoveVector& moves = ((NtesukiMoveItem *)item)->moves;
  for (size_t i = 0; i < moves.size(); ++i)
  {
    osl::ApplyMoveOfTurn::doMove(state, moves[i]);
  }

  board->setState(state);
}
  
const osl::state::SimpleState& NtesukiViewer::getState() const
{
  return board->getState();
}

void NtesukiViewer::toggleOrientation()
{
  board->toggleOrientation();
}

