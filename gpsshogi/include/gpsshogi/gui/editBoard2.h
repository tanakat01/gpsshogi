#ifndef GPSSHOGI_GUI_EDITBOARD2_H
#define GPSSHOGI_GUI_EDITBOARD2_H

#include "gpsshogi/gui/abstractBoard.h"
#include "osl/misc/carray.h"
#include "osl/state/simpleState.h"

class QKeyEvent;

namespace gpsshogi
{
  namespace gui
  {
    class EditBoard2 : public AbstractBoard
    {
      Q_OBJECT
    public:
      EditBoard2(QWidget *parent = 0);
      // throws an exception
      osl::state::SimpleState getState();
      void setState(const osl::state::SimpleState &state);
      void moveReserve(osl::Player, osl::Ptype, osl::Position);
      void reserveToStand(osl::Player);
    public slots:
      void clearState();
    protected:
      virtual osl::Piece getPieceOf(int i);
      virtual int countPiecesOnStand(osl::Player, osl::Ptype);
      virtual osl::Piece getPieceAt(osl::Position);
      virtual osl::Piece getReservePiece(osl::Ptype);
      virtual osl::Piece getStandPiece(osl::Player, osl::Ptype);
      void mousePressEvent(QMouseEvent *);
      void mouseReleaseEvent(QMouseEvent *);
      void keyPressEvent(QKeyEvent *);
      void keyReleaseEvent(QKeyEvent *);
    private:
      template<osl::Ptype ptype> void initPieces();
      osl::misc::CArray<osl::Piece, osl::Position::SIZE> board;
      osl::misc::CArray<osl::Piece, osl::Piece::SIZE> pieces;
      int modifiers;
    };
  }
}

#endif // GPSSHOGI_GUI_EDITBOARD2_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
