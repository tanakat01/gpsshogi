#ifndef _PIECE_PAIR_H
#define _PIECE_PAIR_H
#include "gpsshogi/gui/board.h"
#include "osl/container/pieceValues.h"

class PiecePair : public gpsshogi::gui::Board
{
public:
  PiecePair(osl::state::SimpleState state,
	    QWidget *parent = 0, const char *name = 0);
protected:
  void paintEvent(QPaintEvent *);
  void paintPiece(QPainter *painter, int x, int y, osl::Piece piece);
private:
  osl::container::PieceValues values;
};

#endif //_PIECE_PAIR_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
