#ifndef _MOVE_TREE_H
#define _MOVE_TREE_H
#include <qlistview.h>
#include "osl/move.h"

class MoveTreeItem;
class QPopupMenu;

class MoveTree : public QListView
{
Q_OBJECT
public:
  MoveTree(QWidget *parent = 0, const char *name = 0) : QListView(parent, name) {
    setRootIsDecorated(true);
  }
  void contextMenuEvent(QContextMenuEvent *event);
public slots:
  void expandBest();
  void expandAll();
  void closeAll();
signals:
  void moveGenerate();
protected:
  void expandBestChildren(MoveTreeItem *item);
  virtual void showContextMenu(QPopupMenu *) {
  }
};

class MoveTreeItem : public QListViewItem
{
  // Str1 must correspond to m.
public:
  MoveTreeItem(MoveTree *parent, osl::Move m,
	       QString str1 = QString::null, QString str2 = QString::null,
	       QString str3 = QString::null, QString str4 = QString::null,
	       QString str5 = QString::null, QString str6 = QString::null,
	       QString str7 = QString::null, QString str8 = QString::null)
    : QListViewItem(parent, str1, str2, str3, str4, str5, str6, str7, str8),
      move(m) {
  }
  MoveTreeItem(MoveTreeItem *parent, osl::Move m,
	       QString str1 = QString::null, QString str2 = QString::null,
	       QString str3 = QString::null, QString str4 = QString::null,
	       QString str5 = QString::null, QString str6 = QString::null,
	       QString str7 = QString::null, QString str8 = QString::null)
    : QListViewItem(parent, str1, str2, str3, str4, str5, str6, str7, str8),
      move(m) {
  }
  osl::Move getMove() const {
    return move;
  }
  virtual bool isBestMove() const {
    return true;
  }
  int compare(QListViewItem *i, int col, bool ascending) const;
private:
  osl::Move move;
};

#endif // _MOVE_TREE_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
