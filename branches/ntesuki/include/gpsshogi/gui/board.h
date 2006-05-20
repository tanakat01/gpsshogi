#ifndef GPSSHOGI_GUI_OPENING_EDITOR_BOARD_H
#define GPSSHOGI_GUI_OPENING_EDITOR_BOARD_H
#include <qwidget.h>
#include <qpixmap.h>
#include "osl/state/simpleState.h"

namespace gpsshogi
{
  namespace gui
  {
    class Board : public QWidget
    {
      Q_OBJECT
    public:
      Board(osl::SimpleState state, QWidget *parent = 0);
      QSize sizeHint() const;
      void toggleOrientation();
      void setView(bool sente);
      const osl::state::SimpleState& getState() const {
	return state;
      }
      void setManualMovement(bool enable) {
	allowManualMovement = enable;
      }
      bool isSenteView() const {
	return senteView;
      }
      enum EffectType { NONE, BLACK, WHITE, BOTH };
      void setEffectType(EffectType type) {
	effect = type;
	update();
      }
      EffectType getEffectType() const {
	return effect;
      }
    protected:
      void paintEvent(QPaintEvent *);
      void mousePressEvent(QMouseEvent *);
      void mouseReleaseEvent(QMouseEvent *);
    public slots:
      void move(osl::Move m);
      void setState(osl::state::SimpleState state);
    signals:
      void moved(osl::Move);
      void statusChanged();
    protected:
      virtual void paintPiece(QPainter *painter, int x, int y, osl::Piece piece);
      osl::Piece selectedPiece;
      bool senteView;
      osl::state::SimpleState state;
      const osl::Position getPosition(int x, int y) const;
      const QPoint positionToPoint(const osl::Position position) const;
      const QPixmap pieceToImage(osl::Piece) const;
    private:
      static const int STAND_SIZE = 80;
      static const int BOX_SIZE = 40;
      static const int BLACK_STAND_X = STAND_SIZE + BOX_SIZE * 9 + 20;
      bool allowManualMovement;
      EffectType effect;

      bool isOnBoard(int x, int f) const;
    };
  }
}
#endif // GPSSHOGI_GUI_OPENING_EDITOR_BOARD_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
