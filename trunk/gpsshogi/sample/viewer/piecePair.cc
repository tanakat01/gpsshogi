#include "piecePair.h"

#include "osl/eval/ppair/piecePairPieceEval.h"
#include "osl/eval/endgame/attackDefense.h"

#include <qpainter.h>

PiecePair::PiecePair(osl::state::SimpleState state,
		     int type,
		     QWidget *parent, const char *name)
  : gpsshogi::gui::Board(state, parent, name), type(type)
{
  setManualMovement(false);
}

void PiecePair::paintEvent(QPaintEvent *e)
{
  if (type == ENDING)
    osl::eval::endgame::AttackDefense::setValues(state, values);
  else
    osl::eval::ppair::PiecePairPieceEval::setValues(state, values);
  gpsshogi::gui::Board::paintEvent(e);
}

void PiecePair::paintPiece(QPainter *painter, int x, int y, osl::Piece piece)
{
  painter->drawText(x - 5, y + 15, QString("%1").arg(values[piece.number()]));
  // fixme pieces on stand
}
