#include "movelist.h"
#include "gpsshogi/gui/util.h"

MoveItem::MoveItem(osl::Move m, int weight, QListView *parent)
  : QListViewItem(parent, gpsshogi::gui::Util::moveToString(m),
		  QString("%1").arg(weight)),
    move(m), weight(weight)
{
  setRenameEnabled(1, true);
}

int MoveItem::compare(QListViewItem *i, int col, bool ascending) const
{
  if (col == 1)
  {
    MoveItem *mi = (MoveItem *)i;
    if (weight == mi->weight)
      return 0;
    else if (weight < mi->weight)
      return -1;
    else
      return 1;
  }
  else
    return key(col, ascending).compare(i->key(col, ascending));
}

MoveListView::MoveListView(osl::vector<osl::record::opening::WMove>& moves,
			   QWidget *parent, const char *name, WFlags f)
  : QListView(parent, name, f)
{
  setSelectionMode(Extended);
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
  connect(this, SIGNAL(itemRenamed(QListViewItem *, int, const QString&)),
	  SLOT(renamed(QListViewItem *, int, const QString&)));
  connect(this, SIGNAL(clicked(QListViewItem *, const QPoint&, int)),
	  SLOT(startEdit(QListViewItem *, const QPoint&, int)));
}

void MoveListView::update(QListViewItem *item)
{
  if (!item)
    return;

  MoveItem *m = (MoveItem *)item;
  emit selected(m->getMove(), m->getWeight());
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

void MoveListView::renamed(QListViewItem *item, int column, const QString& text)
{
  assert(column == 1);
  MoveItem *mi = (MoveItem *)item;
  bool ok;
  int newValue = text.toInt(&ok);
  if (!ok || newValue < 0 || newValue > 10000)
  {
    mi->setText(1, QString("%1").arg(mi->getWeight()));
  }
  else
  {
    mi->setWeight(newValue);
    emit updated((MoveItem *)item);
  }
}

void MoveListView::startEdit(QListViewItem *item, const QPoint&, int c)
{
  if (item && c == 1)
  {
    item->startRename(c);
  }
}
