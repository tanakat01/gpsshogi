#include "ntesukiViewer.h"
#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"
#include "osl/apply_move/applyMove.h"

#include <qmessagebox.h>
#include <qlayout.h>
#include <qstring.h>
#include <qtooltip.h>

using gpsshogi::gui::Util;

#ifdef NTESUKI_BRANCH
typedef osl::ntesuki::NtesukiMoveGenerator movegen_t;
#else
typedef osl::ntesuki::GetAttackMoves attack_move_t;
typedef osl::ntesuki::GetDefenseMoves defense_move_t;
#endif

/* ======================================================================
 * NtesukiMoveItem
 */
class NtesukiMoveItem : public MoveTreeItem
{
public:
  bool moves_expanded;
  const osl::ntesuki::PdNtesukiRecord *record;


  NtesukiMoveItem(MoveTree *parent, osl::Move move, QString text,
		  const osl::ntesuki::PdNtesukiRecord *record) :
    MoveTreeItem(parent, move, text), moves_expanded(false), record(record)
  {}
  NtesukiMoveItem(MoveTreeItem *parent, osl::Move move, QString text,
		  const osl::ntesuki::PdNtesukiRecord *record) :
    MoveTreeItem(parent, move, text), moves_expanded(false), record(record)
  {}

  bool isBestMove() const
  {
    if (record)
    {
      for (size_t i = 0; i < osl::ntesuki::PdNtesukiRecord::SIZE; ++i)
      {
	if (
#ifdef NTESUKI_BRANCH
	    record->getValueSlow(osl::BLACK, i).isCheckmateSuccess()
#else
	    record->getPdNtesukiResult(i).isCheckmateSuccess()
#endif
	  )
	{
	  return true;
	}
      }
    }
    return false;
  }

  void paintCell(QPainter *p, const QColorGroup &cg,
		 int column, int width, int align)
  {
    if (column == 0)
    {
      QColorGroup colorGroup(cg);
      QColor bestColor(colorGroup.text());


      if (record == NULL)
      {
	bestColor = QColor("gray");
      }
      else
      {
	for (size_t i = 0; i < osl::ntesuki::PdNtesukiRecord::SIZE; ++i)
	{
	  if (
#ifdef NTESUKI_BRANCH
	      record->getValueSlow(osl::BLACK, i).isCheckmateSuccess()
#else
	      record->getPdNtesukiResult(i).isCheckmateSuccess()
#endif
	      )
	  {
	    int b = 255 - i * 64;
	    if (b < 64) b = 64;
	    bestColor.setRgb(0,0,b);
	    break;
	  }
	  else if (
#ifdef NTESUKI_BRANCH
	      record->getValueSlow(osl::BLACK, i).isCheckmateFail()
#else
	      record->getPdNtesukiResult(i).isCheckmateFail()
#endif
	      )
	  {
	    int r = i * 64;
	    if (r > 255) r = 255;
	    bestColor.setRgb(r,0,0);
	  }
	}
      }

      colorGroup.setColor(QColorGroup::Text, bestColor);
      QListViewItem::paintCell(p, colorGroup, column, width, align);
    }
    else
      QListViewItem::paintCell(p, cg, column, width, align);
  }

  int compare(QListViewItem *i, int col, bool ascending) const
  {
    if (col == 0)
    {
      if (isBestMove())
	return -1;
      else if (((NtesukiMoveItem *)i)->isBestMove())
	return 1;

      else if (record == NULL)
	return 1;
      else if (((NtesukiMoveItem *)i)->record == NULL)
	return -1;
    }
    return MoveTreeItem::compare(i, col, ascending);
  }
};

/* ======================================================================
 * NtesukiTip
 */
class NtesukiTip : public QToolTip
{
public:
  NtesukiTip(QWidget *parent, QListView *w) :
    QToolTip(parent), listView(w)
  {}
protected:
  virtual void maybeTip(const QPoint &pos)
  {
    NtesukiMoveItem *item = (NtesukiMoveItem *)listView->itemAt(pos);
    if (item)
    {
      QRect r = listView->itemRect((QListViewItem *)item);
      QString s;
      if (item->record)
      {
	for (unsigned int i = 0; i < osl::ntesuki::PdNtesukiRecord::SIZE; ++i)
	{
	  std::ostringstream oss;
	  oss << i << " "
	      <<
#ifdef NTESUKI_BRANCH
	    item->record->getValueSlow(osl::BLACK, i)
#else
	    item->record->getPdNtesukiResult(i)
#endif
	      
	      << "\n";
	  s.append(oss.str());
	}
      }
      else
      {
	s.append("not read");
      }
      tip(r, s);
    }
  }
private:
  QListView *listView;
};

/* ======================================================================
 * NtesukiMoveViewer
 * -- the tree of moves
 */
NtesukiMoveViewer::
NtesukiMoveViewer(QWidget *parent,
		  const char *name)
  : MoveTree(parent, name), searcher(NULL)
{
  setRootIsDecorated(true);

  tip = new NtesukiTip(viewport(), this);

  connect(this, SIGNAL(expanded(QListViewItem *)),
	  this, SLOT(expandNode(QListViewItem *)));

  addColumn("Move");
}

NtesukiMoveViewer::~NtesukiMoveViewer()
{
  delete tip;
  delete searcher;
}

void NtesukiMoveViewer::addItem(NtesukiMoveItem *parent)
{
  const osl::ntesuki::PdNtesukiRecord *record = parent->record;
  if(!record) return;

  const osl::ntesuki::NtesukiMoveList moves = record->moves;
#ifdef NTESUKI_BRANCH
  typedef osl::ntesuki::NtesukiMoveList::const_iterator move_it_t;
  for (move_it_t move_it = moves.begin(); move_it != moves.end(); move_it++)
  {
    const osl::ntesuki::NtesukiMove& move = *move_it;
#else
  for (size_t i = 0; i < moves.size(); ++i)
  {
    const osl::ntesuki::NtesukiMove move = moves[i];
#endif
    const osl::ntesuki::PdNtesukiRecord *record_child = move.getRecord();
    
    NtesukiMoveItem *item =
      new NtesukiMoveItem(parent,
			  move.getMove(),
#ifdef NTESUKI_BRANCH
			  Util::moveToString(move.getMove()),
#else
			  move.isAttackBack() ?
			  "AttackBack" : Util::moveToString(move.getMove()),
#endif
			  record_child);

    if (record_child && !record_child->moves.empty())
    {
      item->setExpandable(true);
    }
  }
}

void NtesukiMoveViewer::
expandNode(QListViewItem *qitem)
{
  NtesukiMoveItem *item = (NtesukiMoveItem *)qitem;
  if (item->moves_expanded) return;
  addItem(item);
  item->moves_expanded = true;
}

bool NtesukiMoveViewer::analyze(const osl::state::SimpleState &sstate)
{
  clear();
  unsigned int tableNodeLimit = 2400000;	// for ntesuki searcher ... this consumes around 5.4GB
  unsigned int readNodeLimit  = 10000000;	// for ntesuki searcher

  osl::state::NumEffectState state(sstate);
  // if searching for non-turn player, call state.changeTurn here.
#ifdef NTESUKI_BRANCH
  boost::scoped_ptr<movegen_t> mg(new movegen_t);
#else
  boost::scoped_ptr<osl::ntesuki::NtesukiAttackMoveGenerator> gam(new attack_move_t);
  boost::scoped_ptr<osl::ntesuki::NtesukiDefenseMoveGenerator> gdm(new defense_move_t);
#endif
  volatile bool stop_flag = false;
  if (searcher) delete searcher;
#ifdef NTESUKI_BRANCH
  searcher = new searcher_t (state, mg.get(), tableNodeLimit, &stop_flag, true, 2);
#else
  searcher = new searcher_t (state, gam.get(), gdm.get(),
			     tableNodeLimit, &stop_flag, true, 2);
#endif
  try
  {
    int ntesukiNum = searcher->searchSlow(state.getTurn(), readNodeLimit);
    const bool win = (ntesukiNum != -1);

    osl::hash::HashKey key = osl::hash::HashKey::calcHash(sstate);
#ifdef NTESUKI_BRANCH
    const osl::ntesuki::PdNtesukiTable& table
      = searcher->getTable();
#else
    const osl::ntesuki::PdNtesukiTable& table
      = searcher->getTableSlow(state.getTurn());
#endif
    const osl::ntesuki::PdNtesukiRecord* record
      = table.find(key);
    assert(record);

    /* Adding items
     */
    const osl::ntesuki::NtesukiMoveList moves = record->moves;

#ifdef NTESUKI_BRANCH
  typedef osl::ntesuki::NtesukiMoveList::const_iterator move_it_t;
  for (move_it_t move_it = moves.begin(); move_it != moves.end(); move_it++)
  {
    const osl::ntesuki::NtesukiMove& move = *move_it;
#else
    for (size_t i = 0; i < moves.size(); ++i)
    {
      const osl::ntesuki::NtesukiMove move = moves[i];
#endif
      const osl::ntesuki::PdNtesukiRecord *record_child = move.getRecord();

      NtesukiMoveItem *item =
	new NtesukiMoveItem(this,
			    move.getMove(),
#ifdef NTESUKI_BRANCH
			    Util::moveToString(move.getMove()),
#else
			    move.isAttackBack() ?
			    "AttackBack" : Util::moveToString(move.getMove()),
#endif
			    record_child);
      
      if (record_child && !record_child->moves.empty())
      {
	item->setExpandable(true);
      }
    }

    QMessageBox::information(this, "Ntesuki State",
			     (win ? QString("%1 tesuki").arg(ntesukiNum) : QString("No Ntesuki")));
    return true;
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
NtesukiViewer::
NtesukiViewer(QWidget *parent, const char *name)
  : BoardAndListTabChild(parent, name)
{
  moveTree = new NtesukiMoveViewer(this);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);
  mainLayout->addWidget(moveTree);

  init();
}

bool NtesukiViewer::
analyze(const osl::state::SimpleState &state)
{
  initialState = state;
  board->setState(initialState);
  return ((NtesukiMoveViewer *)moveTree)->analyze(state);
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
