#include "moveTree.h"

#include <qpopupmenu.h>
#include <qaction.h>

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
  contextMenu.exec(event->globalPos());
}

void MoveTree::expandAll()
{
  MoveTreeItem *item = (MoveTreeItem *) selectedItem();
  if (!item)
    return;

  QListViewItemIterator it(item);
  while (it.current())
  {
    if (it.current()->isExpandable())
      it.current()->setOpen(true);
    ++it;
  }
}

void MoveTree::closeAll()
{
  MoveTreeItem *item = (MoveTreeItem *) selectedItem();
  if (!item)
    return;

  for (QListViewItemIterator it(item);
       it.current(); it++)
  {
    if (it.current()->isExpandable())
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
