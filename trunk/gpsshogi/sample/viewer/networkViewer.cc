#include "networkViewer.h"
#include "network/networkClient.h"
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


      bestColor = QColor("gray");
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
  : MoveTree(parent, name)
{
  setRootIsDecorated(true);

  tip = new NetworkTip(viewport(), this);

  addColumn("Move");
}

NetworkMoveViewer::~NetworkMoveViewer()
{
  delete tip;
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

  QPushButton *toggle_login = new QPushButton(tr("LOGIN/LOGOUT"), this);
  QObject::connect(toggle_login, SIGNAL(clicked()),
		   networkClient, SLOT(toggleConnection()));

  QPushButton *send_board = new QPushButton(tr("SEND BOARD TO KIFU-ANALYZER"), this);
  QObject::connect(send_board, SIGNAL(clicked()),
		   SLOT(send_board()));

  QVBoxLayout *sideLayout = new QVBoxLayout(mainLayout);

  sideLayout->addWidget(moveTree);
  sideLayout->addWidget(networkClient);
  sideLayout->addWidget(toggle_login);
  sideLayout->addWidget(send_board);

  init();
}

void
NetworkViewer::
receive_board(QString content)
{
  osl::record::csa::CsaString csa(content.ascii());
  osl::stl::vector<osl::Move> moves;
  osl::stl::vector<int> consumed_time;
  csa.getRecord().getMoves(moves, consumed_time);
  board->setState(csa.getInitialState());
}

void
NetworkViewer::
send_board()
{
  sendBoard(board);
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
