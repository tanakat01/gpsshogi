#ifndef _PIECE_PAIR_H
#define _PIECE_PAIR_H
#include "gpsshogi/gui/board.h"
#include "osl/container/pieceValues.h"

class PiecePair : public gpsshogi::gui::Board
{
public:
  PiecePair(osl::state::SimpleState state,
	    int type,
	    QWidget *parent = 0, const char *name = 0);
protected:
  void paintEvent(QPaintEvent *);
  void paintPiece(QPainter *painter, int x, int y, osl::Piece piece);
private:
  osl::container::PieceValues values;
  int type;

public:
  static const int OPENING = 0;
  static const int ENDING = 1;
  static const int PROGRESS = 2;
};

#endif //_PIECE_PAIR_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
