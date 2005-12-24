#include "copyLabel.h"

#include <qclipboard.h>
#include <qpopupmenu.h>
#include <qapplication.h>

void CopyLabel::contextMenuEvent(QContextMenuEvent *e)
{
  if (text() == "")
    return;

  QPopupMenu* contextMenu = new QPopupMenu(this);
  contextMenu->insertItem("&Copy", this,
			  SLOT(copy()));
  contextMenu->exec(e->globalPos());
  delete contextMenu;
}

void CopyLabel::copy()
{
  QClipboard *clipboard = QApplication::clipboard();
  clipboard->setText(text(), QClipboard::Clipboard);
  if (clipboard->supportsSelection())
  {
    clipboard->setText(text(), QClipboard::Selection);
  }
}
  
