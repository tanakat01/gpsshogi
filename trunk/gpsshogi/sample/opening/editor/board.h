#ifndef _OPENING_EDITOR_BOARD_H
#define _OPENING_EDITOR_BOARD_H
#include <qwidget.h>
#include "osl/simpleState.h"

class Board : public QWidget
{
Q_OBJECT
public:
  Board(osl::SimpleState state, QWidget *parent = 0, const char *name = 0);
  QSize Board::sizeHint() const;
  void Board::paintEvent(QPaintEvent *);
public slots:
  void move(osl::Move m);
  void setState(osl::SimpleState state);
private:
  osl::SimpleState state;
  static const int STAND_SIZE = 80;
  static const int BOX_SIZE = 40;
};

#endif // _OPENING_EDITOR_BOARD_H
