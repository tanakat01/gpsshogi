#include "moveTree.h"
#include "viewer.h"
#include "osl/eval/pieceEval.h"

#include <qpopupmenu.h>
#include <qaction.h>
#include <qheader.h>

void MoveTree::contextMenuEvent(QContextMenuEvent *event)
{
  QPopupMenu contextMenu(this);
  QAction *expandBestAction = new QAction("Expand Best", 0, &contextMenu);
  connect(expandBestAction, SIGNAL(activated()),
	  this, SLOT(expandBest()));
  expandBestAction->addTo(&contextMenu);
  QAction *expandAllAction = new QAction("Expand All", 0, &contextMenu);
  connect(expandAllAction, SIGNAL(activated()),
	  this, SLOT(expandAll()));
  expandAllAction->addTo(&contextMenu);
  QAction *closeAllAction = new QAction("Close All", 0, &contextMenu);
  connect(closeAllAction, SIGNAL(activated()),
	  this, SLOT(closeAll()));
  closeAllAction->addTo(&contextMenu);

  QWidget *widget;
  for (widget = parentWidget(); widget; widget = widget->parentWidget())
  {
    if (widget->inherits("Viewer"))
    {
      break;
    }
  }
  if (widget)
  {
    contextMenu.insertSeparator();
    QAction *moveGenerateAction = new QAction("Show Generated &Moves", 0, this);
    connect(moveGenerateAction, SIGNAL(activated()),
	    (Viewer *) widget, SLOT(moveGenerateDialog()));
    moveGenerateAction->addTo(&contextMenu);
  }

  showContextMenu(&contextMenu);
  if (! selectedItem())
  {
    QPoint pos(event->x(), event->y() - header()->height());
    QListViewItem *item = itemAt(pos);
    if (item)
    {
      setSelected(item, true);
    }
  }
  contextMenu.exec(event->globalPos());
}

void MoveTree::expandAll()
{
  MoveTreeItem *item = (MoveTreeItem *) selectedItem();
  if (!item)
    return;

  for (QListViewItemIterator it(item); it.current(); it++)
  {
    it.current()->setOpen(true);
  }
}

void MoveTree::closeAll()
{
  MoveTreeItem *item = (MoveTreeItem *) selectedItem();
  if (!item)
    return;

  for (QListViewItemIterator it(item); it.current(); it++)
  {
    it.current()->setOpen(false);
  }
}

void MoveTree::expandBest()
{
  expandBestChildren((MoveTreeItem *) selectedItem());
}

void MoveTree::expandBestChildren(MoveTreeItem *item)
{
  if (!item)
    return;

  item->setOpen(true);
  for (MoveTreeItem *child = (MoveTreeItem *)item->firstChild();
       child;
       child = (MoveTreeItem *)child->nextSibling())
  {
    if (child->isBestMove())
    {
      child->setOpen(true);
      expandBestChildren(child);
      break;
    }
  }
}

int MoveTreeItem::compare(QListViewItem *i, int col, bool ascending) const
{
  if (col == 0)
  {
    osl::Move m2 = ((MoveTreeItem *)i)->getMove();
    if ((! move.isNormal()) && (! m2.isNormal()))
      return 0;
    else if (! move.isNormal())
      return -1;
    else if (! m2.isNormal())
      return 1;

    if (move.to().x() < m2.to().x())
      return -1;
    else if (move.to().x() > m2.to().x())
      return 1;
    else
    {
      if (move.to().y() < m2.to().y())
	return -1;
      else if (move.to().y() > m2.to().y())
	return 1;
      else
      {
	int x1 = osl::eval::Ptype_Eval_Table.value(move.ptype()) + osl::eval::Ptype_Eval_Table.value(osl::unpromote(move.ptype()));
	int x2 = osl::eval::Ptype_Eval_Table.value(m2.ptype()) + osl::eval::Ptype_Eval_Table.value(osl::unpromote(m2.ptype()));
	if (x1 < x2)
	  return -1;
	else if (x1 > x2)
	  return 1;
	else return 0;
      }
    }
  }
  else
    return key(col, ascending).compare(i->key(col, ascending));
}
