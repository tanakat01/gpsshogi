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
class NtesukiMoveItem : public MoveTreeItem
{
public:
  NtesukiMoveItem(MoveTree *parent, osl::Move move, QString text) :
    MoveTreeItem(parent, move, text)
  {}
  NtesukiMoveItem(MoveTreeItem *parent, osl::Move move, QString text) :
    MoveTreeItem(parent, move, text)
  {}
  bool isBestMove() const {
    return true;
  }
};

/* ======================================================================
 * NtesukiMoveViewer
 * -- the tree of moves
 */
NtesukiMoveViewer::NtesukiMoveViewer(QWidget *parent, const char *name)
  : MoveTree(parent, name)
{
  setRootIsDecorated(true);
  addColumn("Move");
}

NtesukiMoveViewer::~NtesukiMoveViewer()
{
}

void NtesukiMoveViewer::addItem(NtesukiMoveItem *parent,
				const osl::ntesuki::PdNtesukiTable& table,
				osl::hash::HashKey key)
{
  // *me* is an attack node
  // *child* is a defender node
  // so our *grand children* are attack nodes
  const osl::ntesuki::PdNtesukiRecord *record
    = table.find(key, osl::Position::STAND());
  assert(record);
  assert(record->bestMove != osl::Move::PASS());

  if (record->bestMove == osl::Move::PASS())
  {
    QMessageBox::information(this, "???",
			     QString("best move is a pass for attack?"));
    new NtesukiMoveItem(parent,
			record->bestMove,
			Util::moveToString(record->bestMove)
			.append(QString(", ???")));
    return;
  }
  
  osl::hash::HashKey key_child = key.newHashWithMove(record->bestMove);
  const osl::ntesuki::PdNtesukiRecord *record_child = table.find(key_child, osl::Position::STAND());
  if (!record_child)
  {
    QMessageBox::information(this, "???",
			     QString("record child not found"));
    new NtesukiMoveItem(parent,
			record->bestMove,
			Util::moveToString(record->bestMove)
			.append(QString(", ???")));
    return;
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
				record->bestMove,
				Util::moveToString(record->bestMove)
				.prepend("A ")
				.append(QString(", n=%1").arg(ntesuki)));
  else
    item =  new NtesukiMoveItem(this,
				record->bestMove,
				Util::moveToString(record->bestMove)
				.prepend("A ")
				.append(QString(", n=%1").arg(ntesuki)));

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
    NtesukiMoveItem *newItem = new NtesukiMoveItem(item,
						   m,
						   Util::moveToString(m)
						   .prepend("D")
						   .append(QString(", n=%1").arg(n)));
    addItem(newItem, table, key_grandchild);
  }
}

bool NtesukiMoveViewer::analyze(const osl::state::SimpleState &sstate)
{
  clear();
  int limit = 10000000;
  osl::state::HashEffectState state(sstate);
  // if searching for non-turn player, call state.changeTurn here.
  searcher_t searcher(state, 1000000, false, 3);
  try
  {
    int ntesukiNum = searcher.searchSlow(state.getTurn(), limit);
    const bool win = (ntesukiNum != -1);

    if (win)
    {
      const osl::ntesuki::PdNtesukiTable& table = searcher.getTable();
      addItem(NULL, table, state.getHash());
    }

    QMessageBox::information(this, "Ntesuki State",
			     (win ? QString("%1 tesuki").arg(ntesukiNum) : QString("No Ntesuki")));
    return win;
  }
  catch (std::runtime_error& e)
  {
    QMessageBox::information(this, "Ntesuki State", 
			     QString("failed ") + e.what());
    return false;
  }
}

/* ======================================================================
 * NtesukiViewer
 *  the viewer, with the board on the left and the tree on the right
 */
NtesukiViewer::NtesukiViewer(QWidget *parent, const char *name)
  : BoardAndListTabChild(parent, name)
{
  moveTree = new NtesukiMoveViewer(this);
  board->setManualMovement(false);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);
  mainLayout->addWidget(moveTree);

  connect(moveTree, SIGNAL(clicked(QListViewItem*)),
	  this, SLOT(updateBoardSlot(QListViewItem*)));
  connect(moveTree, SIGNAL(returnPressed(QListViewItem*)),
	  this, SLOT(updateBoardSlot(QListViewItem*)));
}

bool NtesukiViewer::analyze(const osl::state::SimpleState &state)
{
  initialState = state;
  board->setState(initialState);
  return ((NtesukiMoveViewer *)moveTree)->analyze(state);
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
