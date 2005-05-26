#ifndef _BOARD_TABCHILD_H
#define _BOARD_TABCHILD_H
#include "tabchild.h"

namespace gpsshogi
{
  namespace gui
  {
    class Board;
  }
}

class BoardTabChild : public TabChild
{
  Q_OBJECT
public:
  BoardTabChild(QWidget *parent = 0, const char *name = 0);
  void toInitialState();
  osl::Player turn() const;
  const osl::state::SimpleState& getState() const;
  void toggleOrientation();
  void setOrientation(bool sente);
  bool isSenteView() const;
  void copy();
  void enableEffect(bool on);
  bool effectEnabled();
  QWidget *moveGenerateDialog();
signals:
  void statusChanged();
protected:
  gpsshogi::gui::Board *board;
  osl::state::SimpleState initialState;
};

#endif // _BOARD_TABCHILD_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
