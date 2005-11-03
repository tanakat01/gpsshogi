#include "networkViewer.h"
#include "gpsshogi/gui/util.h"
#include "gpsshogi/gui/board.h"
#include "osl/apply_move/applyMove.h"
#include "osl/record/csaRecord.h"
#include "osl/record/csaString.h"

#include <qmessagebox.h>
#include <qlayout.h>
#include <qstring.h>
#include <qtooltip.h>
#include <qlayout.h>

using gpsshogi::gui::Util;

/* ======================================================================
 * NetworkMoveItem
 */
class NetworkMoveItem : public MoveTreeItem
{
public:
  NetworkMoveItem(MoveTree *parent, osl::Move move, QString text) :
    MoveTreeItem(parent, move, text)
  {}
  NetworkMoveItem(MoveTreeItem *parent, osl::Move move, QString text) :
    MoveTreeItem(parent, move, text)
  {}

  void paintCell(QPainter *p, const QColorGroup &cg,
		 int column, int width, int align)
  {
    if (column == 0)
    {
      QColorGroup colorGroup(cg);
      QColor bestColor(colorGroup.text());


      //bestColor = QColor("gray");
      //bestColor.setRgb(0,0,b);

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
      //if should compare, do here
    }
    return MoveTreeItem::compare(i, col, ascending);
  }
};

/* ======================================================================
 * NetworkTip
 */
class NetworkTip : public QToolTip
{
public:
  NetworkTip(QWidget *parent, QListView *w) :
    QToolTip(parent), listView(w)
  {}
protected:
  virtual void maybeTip(const QPoint &pos)
  {
    NetworkMoveItem *item = (NetworkMoveItem *)listView->itemAt(pos);
    if (item)
    {
      QRect r = listView->itemRect((QListViewItem *)item);
      QString s;

      s.append("This is a tip");

      tip(r, s);
    }
  }
private:
  QListView *listView;
};

/* ======================================================================
 * NetworkMoveViewer
 * -- the tree of moves
 */
NetworkMoveViewer::
NetworkMoveViewer(QWidget *parent,
		  const char *name)
  : MoveTree(parent, name), last_move(NULL)
{
  setRootIsDecorated(true);

  tip = new NetworkTip(viewport(), this);

  addColumn("Move");
}

NetworkMoveViewer::~NetworkMoveViewer()
{
  delete tip;
}

void
NetworkMoveViewer::clear()
{
  last_move = NULL;
  MoveTree::clear();
}

void
NetworkMoveViewer::
add(const osl::Move& move)
{
  if (NULL == last_move)
  {
    last_move = new NetworkMoveItem(this, move, Util::moveToString(move));
  }
  else
  {
    last_move = new NetworkMoveItem(last_move, move, Util::moveToString(move));
  }
}
/* ======================================================================
 * NetworkViewer
 *  the viewer, with the board on the left and chat screen on the right
 */
NetworkViewer::
NetworkViewer(QWidget *parent, const char *name)
  : BoardAndListTabChild(parent, name)
{

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);

  moveTree = new NetworkMoveViewer(this);
  moveTree->setMaximumHeight(100);

  networkClient = new NetworkClient(this);
  QObject::connect(networkClient, SIGNAL(gotBoard(QString)),
		   SLOT(receive_board(QString)));
  QObject::connect(networkClient, SIGNAL(gotLastMove(QString)),
		   SLOT(receive_last_move(QString)));

  QVBoxLayout *sideLayout = new QVBoxLayout(mainLayout);

  sideLayout->addWidget(moveTree);
  sideLayout->addWidget(networkClient);

  init();
}

void
NetworkViewer::
setHostname(QString str)
{
  networkClient->setHostname(str);
}

void
NetworkViewer::
setUsername(QString str)
{
  networkClient->setUsername(str);
}

void
NetworkViewer::
setPassword(QString str)
{
  networkClient->setPassword(str);
}

void
NetworkViewer::
connect()
{
  networkClient->openConnection();
}

void
NetworkViewer::
receive_board(QString content)
{
  osl::record::csa::CsaString csa(content.ascii());
  osl::stl::vector<osl::Move> moves;
  osl::stl::vector<int> consumed_time;
  csa.getRecord().getMoves(moves, consumed_time);

  initialState = csa.getInitialState();
  board->setState(csa.getInitialState());

  moveTree->clear();
}

void
NetworkViewer::
receive_last_move(QString content)
{
  osl::Move move = osl::record::csa::strToMove(content.ascii(), board->getState());
  ((NetworkMoveViewer *)moveTree)->add(move);
  toLastState();
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
