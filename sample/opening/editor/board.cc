#include <qsizepolicy.h>
#include <qpainter.h>

#include "board.h"
#include "util.h"
#include "osl/position.h"
#include "osl/applyMove.h"

Board::Board(osl::SimpleState state, QWidget *parent, const char *name)
  : QWidget(parent, name), state(state)
{
  setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize Board::sizeHint() const
{
  return QSize(520, 520);
}

void Board::paintEvent(QPaintEvent *)
{
  QPainter painter(this);
  
  for (int i = 0; i < 10; i++)
  {
    painter.drawLine(STAND_SIZE, i * BOX_SIZE,
		     STAND_SIZE + BOX_SIZE * 9, i * BOX_SIZE);
    painter.drawLine(STAND_SIZE + i * BOX_SIZE, 0,
		     STAND_SIZE + i * BOX_SIZE, BOX_SIZE * 9);
  }

  for (int i = 0; i < 40; i++)
  {
    osl::Piece p = state.getPieceOf(i);
    if (p.isOnBoard())
    {
      osl::Position pos = p.position();
      painter.drawText(STAND_SIZE + BOX_SIZE * (9 - pos.x()),
		       BOX_SIZE * pos.y(),
		       Util::getKanjiPiece(p.ptype()));
    }
  }
}

void Board::move(osl::Move m)
{
  osl::ApplyMoveOfTurn::doMove(state, m);
  update();
}

void Board::setState(osl::SimpleState sstate)
{
  state = sstate;
  update();
}

