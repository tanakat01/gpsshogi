#ifndef _KIFU_VIEWER_H
#define _KIFU_VIEWER_H
#include "tabchild.h"
#include "osl/state/simpleState.h"

namespace gpsshogi
{
  namespace gui
  {
    class Board;
  }
}

class MoveList;

class KifuViewer : public TabChild
{
Q_OBJECT
public:
  KifuViewer(QWidget *parent = 0, const char *name = 0);
  void forward();
  void backward();
  void toInitialState();
  void open(const std::string &filename);
  void open(const std::string &filename, int index);
  const osl::state::SimpleState& getState() const;
  void toggleOrientation();

  int moveCount() const {
    return index + 1;
  }
  osl::Player turn() const;
signals:
  void statusChanged();
private slots:
  void updateIndex(int i) {
    index = i;
    updateStateToIndex(i);
  }
  void boardMoved(osl::Move move);
private:
  void updateStateToIndex(int n);

  gpsshogi::gui::Board *board;
  MoveList *list;
  osl::state::SimpleState initialState;
  int index;
};

#endif // _KIFU_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
