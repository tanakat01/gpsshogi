#include "piecePair.h"

#include "osl/eval/ppair/piecePairPieceEval.h"

#include <qpainter.h>

PiecePair::PiecePair(osl::state::SimpleState state,
		     QWidget *parent, const char *name)
  : gpsshogi::gui::Board(state, parent, name)
{
  setManualMovement(false);
}

void PiecePair::paintEvent(QPaintEvent *e)
{
  osl::eval::ppair::PiecePairPieceEval::setValues(state, values);
  gpsshogi::gui::Board::paintEvent(e);
}

void PiecePair::paintPiece(QPainter *painter, int x, int y, osl::Piece piece)
{
  // fixme consult senteView

  painter->drawText(x, y, QString("%1").arg(values[piece.number()]));
  // fixme pieces on stand
}
