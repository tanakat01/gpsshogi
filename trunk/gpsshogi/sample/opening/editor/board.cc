#include <qsizepolicy.h>
#include <qpainter.h>

#include "board.h"
#include "util.h"
#include "osl/position.h"
#include "osl/applyMove.h"
#include "osl/pieceStand.h"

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
      int x = STAND_SIZE + BOX_SIZE * (9 - pos.x()) + 12; // magic number to center pieces
      int y = BOX_SIZE * pos.y();
      if (p.owner() == osl::WHITE)
      {
	y -= 24;
      }
      painter.drawText(x, y,
		       Util::getKanjiPiece(p.ptype()));
    }
  }
  // Black
  for (unsigned int i = 0; i < osl::PieceStand::order.capacity(); i++)
  {
    int x = STAND_SIZE + BOX_SIZE * 9 + 20;
    int y = BOX_SIZE * 2 + i * BOX_SIZE;
    osl::Ptype pt = osl::PieceStand::order[i];
    int count = state.countPiecesOnStand(osl::BLACK, pt);
    if (count != 0)
    {
      painter.drawText(x, y, Util::getKanjiPiece(pt));
      if (count != 1)
	painter.drawText(x + 20, y, QString(" %1").arg(count));
    }
  }
  // White
  for (unsigned int i = 0; i < osl::PieceStand::order.capacity(); i++)
  {
    int x = 0;
    int y = BOX_SIZE * 9 - i * BOX_SIZE;
    osl::Ptype pt = osl::PieceStand::order[i];
    int count = state.countPiecesOnStand(osl::WHITE, pt);
    if (count != 0)
    {
      painter.drawText(x, y, Util::getKanjiPiece(pt));
      if (count != 1)
	painter.drawText(x + 20, y, QString(" %1").arg(count));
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

