#ifndef _KIFU_VIEWER_H
#define _KIFU_VIEWER_H
#include "boardTabChild.h"
#include "osl/state/simpleState.h"

class MoveList;
class QListBox;

class KifuViewer : public BoardTabChild
{
Q_OBJECT
public:
  KifuViewer(QWidget *parent = 0, const char *name = 0);
  void forward();
  void backward();
  void open(const std::string &filename);
  void open(const std::string &filename, int index);
  void toInitialState();

  int moveCount() const {
    return index + 1;
  }
  osl::state::SimpleState getStateAndMovesToCurrent(osl::stl::vector<osl::Move> &moves);

private slots:
  void updateIndex(int i) {
    index = i;
    updateStateToIndex(i);
  }
  void boardMoved(osl::Move move);
private:
  void updateStateToIndex(int n);

  MoveList *list;
  QListBox *players;
  int index;
  osl::stl::vector<osl::Move> moves;
};

#endif // _KIFU_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
