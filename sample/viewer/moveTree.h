#ifndef _MOVE_TREE_H
#define _MOVE_TREE_H
#include <qlistview.h>
#include "osl/move.h"

class MoveTreeItem;

class MoveTree : public QListView
{
Q_OBJECT
public:
  MoveTree(QWidget *parent = 0, const char *name = 0) : QListView(parent, name) {
    setRootIsDecorated(true);
  }
  void contextMenuEvent(QContextMenuEvent *event);
protected slots:
  void expandBest();
  void expandAll();
  void closeAll();
protected:
  void expandBestChildren(MoveTreeItem *item);
};

class MoveTreeItem : public QListViewItem
{
public:
  MoveTreeItem(MoveTree *parent, osl::Move m, const QString &str)
    : QListViewItem((QListView *)parent, str), move(m) {
  }
  MoveTreeItem(MoveTreeItem *parent, osl::Move m, const QString &str)
    : QListViewItem((QListViewItem *)parent, str), move(m) {
  }
  MoveTreeItem(MoveTree *parent, osl::Move m,
	       QString str1, QString str2,
	       QString str3, QString str4)
    : QListViewItem((QListView *)parent, str1, str2, str3, str4), move(m) {
  }
  MoveTreeItem(MoveTreeItem *parent, osl::Move m,
	       QString str1, QString str2,
	       QString str3, QString str4)
    : QListViewItem((QListViewItem *)parent, str1, str2, str3, str4), move(m) {
  }
  MoveTreeItem(MoveTree *parent, osl::Move m,
	       QString str1, QString str2,
	       QString str3, QString str4,
	       QString str5)
    : QListViewItem(parent, str1, str2, str3, str4, str5),
      move(m) {
  }
  MoveTreeItem(MoveTreeItem *parent, osl::Move m,
	       QString str1, QString str2,
	       QString str3, QString str4,
	       QString str5)
    : QListViewItem(parent, str1, str2, str3, str4, str5),
      move(m) {
  }
  MoveTreeItem(MoveTree *parent, osl::Move m,
	       QString str1, QString str2,
	       QString str3, QString str4,
	       QString str5, QString str6)
    : QListViewItem(parent, str1, str2, str3, str4, str5, str6),
      move(m) {
  }
  MoveTreeItem(MoveTreeItem *parent, osl::Move m,
	       QString str1, QString str2,
	       QString str3, QString str4,
	       QString str5, QString str6)
    : QListViewItem(parent, str1, str2, str3, str4, str5, str6),
      move(m) {
  }
  osl::Move getMove() const {
    return move;
  }
  virtual bool isBestMove() const {
    return true;
  }
private:
  osl::Move move;
};

#endif // _MOVE_TREE_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
