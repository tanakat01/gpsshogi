#include "movelist.h"
#include "util.h"

class MoveItem : public QListViewItem
{
public:
  MoveItem(osl::Move m, int weight, QListView *parent);
  osl::Move getMove() const {
    return move;
  }
private:
  QString moveToString(osl::Move m);
  osl::Move move;
};

MoveItem::MoveItem(osl::Move m, int weight, QListView *parent)
  : QListViewItem(parent, Util::moveToString(m), QString("%1").arg(weight)),
    move(m)
{
}

MoveListView::MoveListView(osl::vector<osl::record::opening::WMove>& moves,
			   QWidget *parent, const char *name, WFlags f)
  : QListView(parent, name, f)
{
  addColumn(tr("Move"));
  addColumn(tr("Weight"));

  for (size_t i = 0; i < moves.size(); i++)
  {
    MoveItem *item = new MoveItem(moves[i].getMove(),
				  moves[i].getWeight(), this);
    insertItem(item);
  }
  connect(this, SIGNAL(doubleClicked(QListViewItem *, const QPoint&, int)),
	  SLOT(update(QListViewItem *)));
}

void MoveListView::update(QListViewItem *item)
{
  if (!item)
    return;

  MoveItem *m = (MoveItem *)item;
  emit selected(m->getMove());
}

void MoveListView::update(osl::vector<osl::record::opening::WMove> moves)
{
  clear();
  for (size_t i = 0; i < moves.size(); i++)
  {
    MoveItem *item = new MoveItem(moves[i].getMove(),
				  moves[i].getWeight(), this);
    insertItem(item);
  }
}
