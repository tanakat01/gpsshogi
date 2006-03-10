#include "ntesukiViewer.h"
#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"
#include "ntesukisearchdialog.h"
#include "osl/apply_move/applyMove.h"
#include "osl/ntesuki/pdNtesukiResult.h"

#include <qglobal.h>
#if QT_VERSION >= 0x040000
#include <Q3ProgressDialog>
#else
#include <qprogressdialog.h>
#define Q3ProgressDialog QProgressDialog
#endif
#include <qmessagebox.h>
#include <qlayout.h>
#include <qstring.h>
#include <qtooltip.h>
#include <qthread.h>
#include <qspinbox.h>
#include <qapplication.h>
#include <sstream>

using gpsshogi::gui::Util;

using namespace osl;
using namespace osl::ntesuki;

#ifdef NTESUKI_BRANCH
typedef NtesukiMoveGenerator movegen_t;
#else
typedef GetAttackMoves attack_move_t;
typedef GetDefenseMoves defense_move_t;
#endif

#ifdef NTESUKI_BRANCH
#define GET_VALUE(r,i) (r->getValueSlow(BLACK, i))
#define GET_VALUE_OP(r,i) (r->getValueSlow(WHITE, i))
#else
#define GET_VALUE(r,i) (r->getPdNtesukiResult(i))
#define GET_VALUE_OP(r,i) (r->getPdNtesukiResult(i))
#endif

/* ======================================================================
 * NtesukiMoveItem
 */

static QString
proof_str(const PdNtesukiRecord *record,
	  int i)
{
  if (!record)
  {
    return QString("N/A");
  }
  int proof = GET_VALUE(record,i).proof();
  if (proof > PdNtesukiResult::PROOF_LIMIT)
  {
    return QString("INF");
  }
  else
  {
    return QString::number(proof);
  }
}

static QString
disproof_str(const PdNtesukiRecord *record,
	     int i)
{
  if (!record)
  {
    return QString("N/A");
  }
  int disproof = GET_VALUE(record, i).disproof();
  if (disproof > PdNtesukiResult::DISPROOF_LIMIT)
  {
    return QString("INF");
  }
  else
  {
    return QString::number(disproof);
  }
}


class NtesukiMoveItem : public MoveTreeItem
{
public:
  bool moves_expanded, is_pass;
  const PdNtesukiRecord *record;
  const NtesukiMove *ntesuki_move;

  NtesukiMoveItem(MoveTree *parent, Move move,
		  QString text, QString text2,
		  const PdNtesukiRecord *record,
		  const NtesukiMove *ntesuki_move) :
    MoveTreeItem(parent, move, text,
		 proof_str(record, 1),
		 disproof_str(record, 1),
		 proof_str(record, 0),
		 disproof_str(record, 0),
		 text2
		 ),
    moves_expanded(false), record(record), ntesuki_move(ntesuki_move)
  {
    is_pass = (text2 == "PASS");
  }
  NtesukiMoveItem(MoveTreeItem *parent, Move move,
		  QString text, QString text2,
		  const PdNtesukiRecord *record,
		  const NtesukiMove *ntesuki_move) :
    MoveTreeItem(parent, move, text,
		 proof_str(record, 1),
		 disproof_str(record, 1),
		 proof_str(record, 0),
		 disproof_str(record, 0),
		 text2
		 ),
    moves_expanded(false), record(record), ntesuki_move(ntesuki_move)
  {
    is_pass = (text2 == "PASS");
  }

  bool isBestMove() const
  {
    if (record)
    {
      for (size_t i = 0; i < PdNtesukiRecord::SIZE; ++i)
      {
	if (GET_VALUE(record, i).isCheckmateSuccess())
	{
	  return true;
	}
      }
    }
    return false;
  }

  bool isBySimulation() const
  {
#ifdef NTESUKI_BRANCH
    if (!ntesuki_move) return false;
    return ntesuki_move->isBySimulation();
#else
    return false;
#endif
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
	int g = 0;
#ifdef NTESUKI_BRANCH
	if (ntesuki_move)
	{
	  if (ntesuki_move->isImmediateCheckmate())
	  {
	    g = 255;
	  }
	  else if(ntesuki_move->isBySimulation())
	  {
	    g = 127;
	  }
	}
#endif

	for (size_t i = 0; i < PdNtesukiRecord::SIZE; ++i)
	{
	  PdNtesukiResult result = GET_VALUE(record, i);

	  if (result.isCheckmateSuccess())
	  {
	    int b = 255 - i * 64;
	    if (b < 64) b = 64;
	    bestColor.setRgb(0,g,b);
	    break;
	  }
	  else if (result.isCheckmateFail())
	  {
	    int r = i * 64 + 128;
	    if (r > 255) r = 255;
	    bestColor.setRgb(r,g,0);
	  }
	}
      }

      colorGroup.setColor(QColorGroup::Text, bestColor);
      Q3ListViewItem::paintCell(p, colorGroup, column, width, align);
    }
    else
      Q3ListViewItem::paintCell(p, cg, column, width, align);
  }

  int compare(Q3ListViewItem *i, int col, bool ascending) const
  {
    if (is_pass)
      return -1;
    else if (((NtesukiMoveItem *)i)->is_pass)
      return 1;
    else if (record == NULL)
      return 1;
    else if (((NtesukiMoveItem *)i)->record == NULL)
      return -1;
    else if (isBySimulation())
      return 1;
    else if (((NtesukiMoveItem *)i)->isBySimulation())
      return -1;
    else if (isBestMove())
      return -1;
    else if (((NtesukiMoveItem *)i)->isBestMove())
      return 1;

    return MoveTreeItem::compare(i, col, ascending);
  }
};

#if QT_VERSION < 0x040000
/* ======================================================================
 * NtesukiTip
 */
class NtesukiTip : public QToolTip
{
public:
  NtesukiTip(QWidget *parent, Q3ListView *w) :
    QToolTip(parent), listView(w)
  {}
protected:
  virtual void maybeTip(const QPoint &pos)
  {
    NtesukiMoveItem *item = (NtesukiMoveItem *)listView->itemAt(pos);
    if (item)
    {
      QRect r = listView->itemRect((Q3ListViewItem *)item);
      QString s;
      if (item->record)
      {
	for (unsigned int i = 0; i < PdNtesukiRecord::SIZE; ++i)
	{
	  std::ostringstream oss;
	  oss << i << " "
	      << GET_VALUE_OP(item->record, i)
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
  Q3ListView *listView;
};
#endif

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

#if QT_VERSION < 0x040000
  tip = new NtesukiTip(viewport(), this);
#endif

#if QT_VERSION >= 0x040000
  connect(this, SIGNAL(expanded(Q3ListViewItem *)),
	  this, SLOT(expandNode(Q3ListViewItem *)));
#else
  connect(this, SIGNAL(expanded(QListViewItem *)),
	  this, SLOT(expandNode(QListViewItem *)));
#endif

  addColumn("Move");
  addColumn("1 pn");
  addColumn("1 dn");
  addColumn("0 pn");
  addColumn("0 dn");
  addColumn("Flags");
}

NtesukiMoveViewer::~NtesukiMoveViewer()
{
#if QT_VERSION < 0x040000
  delete tip;
#endif
  delete searcher;
}

#ifdef NTESUKI_BRANCH
static QString
ntesukiMoveToString(const NtesukiMove& move)
{
  //TODO might want to use QTextStream or something
  std::ostringstream oss;
  move.flagsToStream(oss);
  const std::string move_str = oss.str();
  QString ret(move_str.c_str());
  return ret;
}
#endif

void NtesukiMoveViewer::addItem(NtesukiMoveItem *parent)
{
  const PdNtesukiRecord *record = parent->record;
  if(!record) return;

  const NtesukiMoveList moves = record->moves;
#ifdef NTESUKI_BRANCH
  const PdNtesukiRecord *record_pass = record->getPass();
  if (record_pass)
  {
    Move pass = Move::PASS(record->turn());
    NtesukiMoveItem *item =
      new NtesukiMoveItem(parent, pass,
			  Util::moveToString(pass),
			  "PASS", record_pass, NULL);

    if (!record_pass->moves.empty())
    {
      item->setExpandable(true);
    }
  }

  typedef NtesukiMoveList::const_iterator move_it_t;
  for (move_it_t move_it = moves.begin(); move_it != moves.end(); move_it++)
  {
    const NtesukiMove& move = *move_it;
#else
  for (size_t i = 0; i < moves.size(); ++i)
  {
    const NtesukiMove move = moves[i];
#endif
    const PdNtesukiRecord *record_child = move.getRecord();
    
    NtesukiMoveItem *item =
      new NtesukiMoveItem(parent,
			  move.getMove(),
#ifdef NTESUKI_BRANCH
			  Util::moveToString(move.getMove()),
			  ntesukiMoveToString(move),
#else
			  move.isAttackBack() ?
			  "AttackBack" : Util::moveToString(move.getMove()),
			  "",
#endif
			  record_child,
			  &move);

    if (record_child && !record_child->moves.empty())
    {
      item->setExpandable(true);
    }
  }
}

void NtesukiMoveViewer::
expandNode(Q3ListViewItem *qitem)
{
  NtesukiMoveItem *item = (NtesukiMoveItem *)qitem;
  if (item->moves_expanded) return;
  addItem(item);
  item->moves_expanded = true;
}

class NtesukiSearchThread : public QThread
{
public:
  NtesukiSearchThread(NtesukiMoveViewer::searcher_t *searcher,
		      Player player,
		      int readNodeLimit,
		      int &ntesukiNum)
    : searcher(searcher), player(player), readNodeLimit(readNodeLimit),
      ntesukiNum(ntesukiNum)
  {
  }
  virtual void run()
  {
    ntesukiNum = searcher->searchSlow(player, readNodeLimit);
  }
private:
  NtesukiMoveViewer::searcher_t *searcher;
  Player player;
  const int readNodeLimit;
  int& ntesukiNum;
};

struct NtesukiSearchCanceled : public std::runtime_error
{
  NtesukiSearchCanceled()
    : std::runtime_error("Search Canceled")
  {
  }
};

bool NtesukiMoveViewer::
analyze(const state::SimpleState &sstate)
{
  clear();

  unsigned int tableNodeLimit = 2400000;	// for ntesuki searcher ... this consumes around 5.4GB
  unsigned int readNodeLimit  = 10000000;	// for ntesuki searcher
  int time_limit = 60;

  NtesukiSearchDialog dialog(this);
  int result = dialog.exec();

  if (result != QDialog::Accepted)
  {
    return false;
  }

  readNodeLimit = dialog.nodeLimitBox->value();
  tableNodeLimit = dialog.tableSizeLimitBox->value();
  time_limit = dialog.searchTimeBox->value();
  
  state::NumEffectState state(sstate);
  // if searching for non-turn player, call state.changeTurn here.
#ifdef NTESUKI_BRANCH
  boost::scoped_ptr<movegen_t> mg(new movegen_t);
#else
  boost::scoped_ptr<NtesukiAttackMoveGenerator> gam(new attack_move_t);
  boost::scoped_ptr<NtesukiDefenseMoveGenerator> gdm(new defense_move_t);
#endif
#ifdef NTESUKI_BRANCH
  volatile int stop_flag = 0;
#else
  volatile bool stop_flag = false;
#endif
  if (searcher) delete searcher;
#ifdef NTESUKI_BRANCH
  searcher = new searcher_t (state, mg.get(), tableNodeLimit, &stop_flag, true, 2);
#else
  searcher = new searcher_t (state, gam.get(), gdm.get(),
			     tableNodeLimit, &stop_flag, true, 2);
#endif

  int ntesukiNum;

  NtesukiSearchThread thread(searcher,
			     state.getTurn(),
			     readNodeLimit,
			     ntesukiNum);
  try
  {
    thread.start();

    Q3ProgressDialog progress("Searching...", "Abort Search", time_limit,
			      this, 0, true);
    
    for (int i = 0; i < time_limit; i++)
    {
      timespec rq = { 1, 0 }, rm;
      nanosleep(&rq, &rm);
      progress.setProgress(i);
      qApp->processEvents();
      
      if (progress.wasCanceled())
      {
	stop_flag = true;
	thread.wait();
	progress.setProgress(time_limit);
	throw(NtesukiSearchCanceled());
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
    
    if (!stop_flag) stop_flag = true;
    thread.wait();
    progress.setProgress(time_limit);

    QString finish_message;
    if (ntesukiNum == 0)
    {
      finish_message = tr("Tsumi Found: %1 nodes")
	.arg(searcher->getNodeCount());
    }
    else if (ntesukiNum > 0)
    {
      finish_message = tr("%1tesuki Found: %2 nodes")
	.arg(ntesukiNum)
	.arg(searcher->getNodeCount());
    }
    else if (ntesukiNum == -1)
    {
      finish_message = tr("No ntesuki Found: %1 nodes")
	.arg(searcher->getNodeCount());
    }
    else if (ntesukiNum == -2)
    {
      finish_message = tr("Read Limit Reached: %1 nodes")
	.arg(searcher->getNodeCount());
    }
    else
    {
      finish_message = tr("Unknown value %1 returned")
	.arg(ntesukiNum);
    }
    
    QMessageBox::information(this, "Ntesuki State", finish_message);
  }
  catch (TableFull e)
  {
    QMessageBox::information(this, "Ntesuki State", 
			     "Table full");
  }
  catch (NtesukiSearchCanceled e)
  {
    QMessageBox::information(this, "Ntesuki State", 
			     "Search canceled");
  }
  catch (std::runtime_error& e)
  {
    QMessageBox::information(this, "Ntesuki State", 
			     QString("failed ") + e.what());
    return false;
  }
  

  hash::HashKey key = hash::HashKey::calcHash(sstate);
#ifdef NTESUKI_BRANCH
  const PdNtesukiTable& table
    = searcher->getTable();
#else
  const PdNtesukiTable& table
    = searcher->getTableSlow(state.getTurn());
#endif
  const PdNtesukiRecord* record
    = table.find(key);
  assert(record);

  /* Adding items
   */
  const NtesukiMoveList moves = record->moves;

#ifdef NTESUKI_BRANCH
  {//add pass
    const PdNtesukiRecord *record_pass = record->getPass();
    if (record_pass)
    {
      Move pass = Move::PASS(record->turn());
      NtesukiMoveItem *item =
	new NtesukiMoveItem(this, pass,
			    Util::moveToString(pass),
			    "PASS", record_pass, NULL);
      
      if (!record_pass->moves.empty())
      {
	item->setExpandable(true);
      }
    }
  }
  typedef NtesukiMoveList::const_iterator move_it_t;
  for (move_it_t move_it = moves.begin(); move_it != moves.end(); move_it++)
  {
    const NtesukiMove& move = *move_it;
#else
  for (size_t i = 0; i < moves.size(); ++i)
  {
    const NtesukiMove move = moves[i];
#endif
    const PdNtesukiRecord *record_child = move.getRecord();
    
    NtesukiMoveItem *item =
      new NtesukiMoveItem(this,
			  move.getMove(),
#ifdef NTESUKI_BRANCH
			  Util::moveToString(move.getMove()),
			  ntesukiMoveToString(move),
#else
			  move.isAttackBack() ?
			  "AttackBack" : Util::moveToString(move.getMove()),
			  "",
#endif
			  record_child,
			  &move);
    
    if (record_child && !record_child->moves.empty())
    {
      item->setExpandable(true);
    }
  }
  
  return true;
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
analyze(const state::SimpleState &state)
{
  initialState = state;
  board->setState(initialState);
  return ((NtesukiMoveViewer *)moveTree)->analyze(state);
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
