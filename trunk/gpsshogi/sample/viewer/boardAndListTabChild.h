#ifndef _BOARD_AND_LIST_TABCHILD_H
#define _BOARD_AND_LIST_TABCHILD_H
#include "boardTabChild.h"

class MoveTree;
class QListViewItem;

class BoardAndListTabChild : public BoardTabChild
{
Q_OBJECT
public:
  BoardAndListTabChild(QWidget *parent = 0, const char *name = 0);
  void forward();
  void backward();
  int moveCount() const {
    return numMoves;
  }
  osl::state::SimpleState getStateAndMovesToCurrent(osl::stl::vector<osl::Move> &moves);
  void toLastState();
public slots:
  QWidget *moveGenerateDialog();
private slots:
  void updateBoardSlot(QListViewItem *item);
protected:
  virtual void updateBoard(QListViewItem *item);
  void init();
  bool tryForward();

  MoveTree *moveTree;
  int numMoves;
  int moveGenerateLimit;
};

#endif // _BOARD_AND_LIST_TABCHILD_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
