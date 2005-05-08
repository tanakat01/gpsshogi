#include "ntesukiViewer.h"
#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"
#include "osl/apply_move/applyMove.h"
#include "osl/ntesuki/ntesukiMoveGenerator.h"

#include <qmessagebox.h>
#include <qlayout.h>
#include <qstring.h>

using gpsshogi::gui::Util;

typedef osl::ntesuki::GetAttackMoves attack_move_t;
typedef osl::ntesuki::GetDefenseMoves defense_move_t;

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


  for (size_t i = 0; i < osl::ntesuki::PdNtesukiRecord::SIZE; ++i)
  {
    if (record->getBestMove(i).isNormal())
    {
      osl::hash::HashKey key_child = key.newHashWithMove(record->getBestMove(i).getMove());
      const osl::ntesuki::PdNtesukiRecord *record_child = table.find(key_child, osl::Position::STAND());
      if (!record_child)
      {
	QMessageBox::information(this, "???",
				 QString("record child not found"));
	new NtesukiMoveItem(parent,
			    record->getBestMove(i).getMove(),
			    Util::moveToString(record->getBestMove(i).getMove())
			    .append(QString(", ???")));
	return;
      }
      assert(record_child);

      int ntesuki = 0;
      for (;
	   !(record_child->getPdNtesukiResult(ntesuki).isCheckmateSuccess());
	   ++ntesuki)
      {}
    
      osl::ntesuki::NtesukiMoveList moves = record_child->moves;
      
      NtesukiMoveItem *item = NULL;
      if (parent)
	item =  new NtesukiMoveItem(parent,
				    record->getBestMove(ntesuki).getMove(),
				    Util::moveToString(record->getBestMove(ntesuki).getMove())
				    .prepend("A ")
				    .append(QString(", n=%1").arg(ntesuki)));
      else
	item =  new NtesukiMoveItem(this,
				    record->getBestMove(ntesuki).getMove(),
				    Util::moveToString(record->getBestMove(ntesuki).getMove())
				    .prepend("A ")
				    .append(QString(", n=%1").arg(ntesuki)));
    
      for (size_t i = 0; i < moves.size(); ++i)
      {
	osl::Move m = moves[i].getMove();
	osl::hash::HashKey key_grandchild = key_child.newHashWithMove(m);
	const osl::ntesuki::PdNtesukiRecord *record_grandchild
	  = table.find(key_grandchild, osl::Position::STAND());
	assert(record_grandchild);
      
	int n = 0;
	for (;
	     !(record_child->getPdNtesukiResult(n).isCheckmateSuccess());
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
  }
}

bool NtesukiMoveViewer::analyze(const osl::state::SimpleState &sstate)
{
  clear();
  unsigned int tableNodeLimit = 2400000;	// for ntesuki searcher ... this consumes around 5.4GB
  unsigned int readNodeLimit  = 10000000;	// for ntesuki searcher

  osl::state::NumEffectState state(sstate);
  // if searching for non-turn player, call state.changeTurn here.
  boost::scoped_ptr<osl::ntesuki::NtesukiAttackMoveGenerator> gam(new attack_move_t);
  boost::scoped_ptr<osl::ntesuki::NtesukiDefenseMoveGenerator> gdm(new defense_move_t);

  volatile bool stop_flag = false;
  searcher_t searcher(state, gam.get(), gdm.get(),
		      tableNodeLimit, &stop_flag, true, 2);

  try
  {
    int ntesukiNum = searcher.searchSlow(state.getTurn(), readNodeLimit);
    const bool win = (ntesukiNum != -1);

    if (win)
    {
      const osl::ntesuki::PdNtesukiTable& table = searcher.getTableSlow(state.getTurn());
      addItem(NULL, table, osl::hash::HashKey::calcHash(state));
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
#if 0
void NtesukiViewer::paintCell(QPainter *p, const QColorGroup &cg,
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
#endif

/* ======================================================================
 * NtesukiViewer
 *  the viewer, with the board on the left and the tree on the right
 */
NtesukiViewer::NtesukiViewer(QWidget *parent, const char *name)
  : BoardAndListTabChild(parent, name)
{
  moveTree = new NtesukiMoveViewer(this);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);
  mainLayout->addWidget(moveTree);

  init();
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
