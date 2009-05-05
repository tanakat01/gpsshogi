#include "copyLabel.h"

#include <qclipboard.h>
#if QT_VERSION >= 0x040000
#include <Q3PopupMenu>
#include <QContextMenuEvent>
#else
#include <qpopupmenu.h>
#define Q3PopupMenu QPopupMenu
#endif
#include <qapplication.h>

void CopyLabel::contextMenuEvent(QContextMenuEvent *e)
{
  if (text() == "")
    return;

  Q3PopupMenu* contextMenu = new Q3PopupMenu(this);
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
  
