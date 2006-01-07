#include <qsizepolicy.h>
#include <qpainter.h>
#include <qmessagebox.h>
#include <qcursor.h>

#include "gpsshogi/gui/board.h"
#include "osl/position.h"
#include "osl/apply_move/applyMove.h"
#include "osl/pieceStand.h"
#include "osl/state/numEffectState.h"

#if QT_VERSION >= 0x040000
#include <QMouseEvent>
// We don't need this as Qt 4 defaults to double buffering
#define WNoAutoErase (Qt::WFlags)0
#endif

gpsshogi::gui::Board::Board(osl::state::SimpleState state,
			    QWidget *parent)
  : QWidget(parent, WNoAutoErase),
    selectedPiece(osl::Piece::EMPTY()),
    senteView(true), state(state), allowManualMovement(true),
    effect(NONE)
{
  setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize gpsshogi::gui::
Board::sizeHint() const
{
  return QSize(520, 520);
}

const QPixmap gpsshogi::gui::
Board::pieceToImage(osl::Piece p) const
{
  QString prefix;
  if ((p.owner() == osl::BLACK && senteView)
      || (p.owner() == osl::WHITE && !senteView))
  {
    prefix = "";
  }
  else
  {
    prefix = "r";
  }
  QString imagename;
  switch (p.ptype())
  {
  case osl::PAWN:
    imagename = "fu.png";
    break;
  case osl::LANCE:
    imagename = "kyo.png";
    break;
  case osl::KNIGHT:
    imagename = "kei.png";
    break;
  case osl::SILVER:
    imagename = "gin.png";
    break;
  case osl::GOLD:
    imagename = "kin.png";
    break;
  case osl::BISHOP:
    imagename = "kaku.png";
    break;
  case osl::ROOK:
    imagename = "hi.png";
    break;
  case osl::KING:
    imagename = "gyoku.png";
    break;
  case osl::PPAWN:
    imagename = "to.png";
    break;
  case osl::PLANCE:
    imagename = "nkyo.png";
    break;
  case osl::PKNIGHT:
    imagename = "nkei.png";
    break;
  case osl::PSILVER:
    imagename = "ngin.png";
    break;
  case osl::PBISHOP:
    imagename = "uma.png";
    break;
  case osl::PROOK:
    imagename = "ryu.png";
    break;
  default:
    abort();
  }
#if QT_VERSION >= 0x040000
  return QPixmap(":/images/" + prefix + imagename);
#else  
  return QPixmap::fromMimeSource(prefix + imagename);
#endif
}

void gpsshogi::gui::
Board::paintPiece(QPainter *painter, int x, int y, osl::Piece piece)
{
  painter->drawPixmap(x, y, pieceToImage(piece));
}

void gpsshogi::gui::
Board::paintEvent(QPaintEvent *)
{
#if QT_VERSION >= 0x040000
  QPainter painter(this);
#else
  QPixmap pixmap(width(), height());

  QPainter painter(&pixmap);
  QBrush brush(effect == NONE ? backgroundColor() : QColor("white"));
  painter.fillRect(0, 0, width(), height(), brush);
#endif
  
  if (effect != NONE)
  {
    osl::state::NumEffectState nState(state);
    for (int x = 1; x <= 9; x++)
    {
      for (int y = 1; y <= 9; y++)
      {
	int r = 255;
	int g = 255;
	int b = 255;
	const osl::Position pos(x, y);
	int black_count = nState.countEffect(osl::BLACK, pos);
	int white_count = nState.countEffect(osl::WHITE, pos);

	if (effect != WHITE)
	  r = std::max(255 - black_count * 16, 0);
	if (effect != BLACK)
	  b = std::max(255 - white_count * 16, 0);
	g = std::max(255 - (black_count + white_count) * 16, 0);
	
	{
	  QColor color(r, g, b);
	  QPoint point = positionToPoint(pos);
	  QBrush brush(color);
	  painter.fillRect(point.x(), point.y(), BOX_SIZE, BOX_SIZE, brush);
	}
      }
    }
  }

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
    if (p.isOnBoard() && p != selectedPiece)
    {
      QPoint point = positionToPoint(p.position());
      int x = point.x() + 10; // magic number to center pieces
      int y = point.y() + 10;

      paintPiece(&painter, x, y, p);
    }
  }
  // Black
  for (unsigned int i = 0; i < osl::PieceStand::order.capacity(); i++)
  {
    int y = BOX_SIZE * 2 + i * BOX_SIZE;
    osl::Ptype pt = osl::PieceStand::order[i];
    osl::Player player = senteView ? osl::BLACK : osl::WHITE;
    int count = state.countPiecesOnStand(player, pt);
    if (! selectedPiece.isEmpty() && selectedPiece.owner() == player
	&& !selectedPiece.isOnBoard() && selectedPiece.ptype() == pt)
      count--;
    if (count > 0)
    {
      osl::Piece p(player, pt, 0, osl::Position::STAND());
      painter.drawPixmap(BLACK_STAND_X + 10, y + 10, pieceToImage(p));
      if (count != 1)
	painter.drawText(BLACK_STAND_X + 20, y + 30, QString(" %1").arg(count));
    }
  }
  // White
  for (unsigned int i = 0; i < osl::PieceStand::order.capacity(); i++)
  {
    int x = 0;
    int y = BOX_SIZE * 9 - i * BOX_SIZE;
    osl::Ptype pt = osl::PieceStand::order[i];
    osl::Player player = senteView ? osl::WHITE : osl::BLACK;
    int count = state.countPiecesOnStand(player, pt);
    if (! selectedPiece.isEmpty() && selectedPiece.owner() == player
	&& !selectedPiece.isOnBoard() && selectedPiece.ptype() == pt)
      count--;
    if (count > 0)
    {
      osl::Piece p(player, pt, 0, osl::Position::STAND());
      painter.drawPixmap(x + 10, y + 10, pieceToImage(p));
      if (count != 1)
	painter.drawText(x + 20, y + 30, QString(" %1").arg(count));
    }
  }
#if QT_VERSION >= 0x040000
  painter.end();
#else
  bitBlt(this, 0, 0, &pixmap, 0, 0, width(), height());
#endif
}

bool gpsshogi::gui::
Board::isOnBoard(int x, int y) const
{
  if ((STAND_SIZE <= x && x <= STAND_SIZE + 9 * BOX_SIZE)
      && (0 <= y && y <= BOX_SIZE * 9))
    return true;
  else
    return false;
}

osl::Position gpsshogi::gui::
Board::getPosition(int x, int y)
{
  if (isOnBoard(x, y))
  {
    int board_x = 9 - (x - STAND_SIZE) / BOX_SIZE;
    int board_y = y / BOX_SIZE + 1;
    if (!senteView)
    {
      board_x = 10 - board_x;
      board_y = 10 - board_y;
    }
    return osl::Position(board_x, board_y);
  }
  else
    return osl::Position::STAND();
}

void gpsshogi::gui::
Board::mousePressEvent(QMouseEvent *e)
{
  if (!allowManualMovement)
    return;
  osl::Position pos = getPosition(e->x(), e->y());
  if (! pos.isPieceStand())
  {
    osl::Piece piece = state.getPieceAt(pos);
    if (piece.isPiece() && piece.owner() == state.getTurn())
      selectedPiece = state.getPieceAt(pos);
  }
  else
  {
    int pieceNum = -1;
    if (((state.getTurn() == osl::BLACK && senteView)
	 || (state.getTurn() == osl::WHITE && !senteView))
	&& BLACK_STAND_X <= e->x() && e->x() <= BLACK_STAND_X + BOX_SIZE)
    {
      pieceNum = (e->y() - BOX_SIZE * 2) / BOX_SIZE;
    }
    if (((state.getTurn() == osl::WHITE && senteView)
	 || (state.getTurn() == osl::BLACK && !senteView))
	&& 0 <= e->x() && e->x() <= 0 + BOX_SIZE)
    {
      pieceNum = 9 - (e->y() / BOX_SIZE);
    }
    if (0 <= pieceNum && pieceNum < (int)osl::PieceStand::order.capacity())
    {
      osl::Ptype pt = osl::PieceStand::order[pieceNum];
      for (int i = 0; i < 40; i++)
      {
	const osl::Piece p = state.getPieceOf(i);
	if (p.ptype() == pt && p.position() == osl::Position::STAND()
	    && p.owner() == state.getTurn())
	{
	  selectedPiece = p;
	  break;
	}
      }
    }
  }
  if (!selectedPiece.isEmpty())
  {
    QCursor cursor(pieceToImage(selectedPiece));
    setCursor(cursor);
    update();
  }
}

void gpsshogi::gui::
Board::mouseReleaseEvent(QMouseEvent *e)
{
  if (!selectedPiece.isEmpty())
  {
    osl::Position pos = getPosition(e->x(), e->y());
    if (! pos.isPieceStand() && state.getPieceAt(pos).ptype() != osl::KING)
    {
      osl::Move mv = osl::Move::INVALID();
      osl::Move m(selectedPiece.position(), pos,
		  selectedPiece.ptype(),
		  state.getPieceAt(pos).ptype(),
		  false, state.getTurn());
      if (state.isValidMove(m, false))
	mv = m;

      osl::Ptype piece = selectedPiece.ptype();
      if (osl::isBasic(piece) && piece != osl::KING && piece != osl::GOLD
	  && selectedPiece.position() != osl::Position::STAND()
	  && (((state.getTurn() == osl::BLACK && 1 <= pos.y() && pos.y() <= 3)
	      || (state.getTurn() == osl::WHITE
		  && 7 <= pos.y() && pos.y() <= 9))
	      || ((state.getTurn() == osl::BLACK
		   && 1 <= selectedPiece.position().y() && selectedPiece.position().y() <= 3)
		  || (state.getTurn() == osl::WHITE
		      && 7 <= selectedPiece.position().y() && selectedPiece.position().y() <= 9))))
      {
	osl::Move promote_move(selectedPiece.position(), pos,
			       osl::promote(selectedPiece.ptype()),
			       state.getPieceAt(pos).ptype(),
			       true, state.getTurn());
	if (state.isValidMove(promote_move, false))
	{
	  // non-promote move is invalid
	  if (! mv.isNormal())
	    mv = promote_move;
	  else
	  {
	    int ret = QMessageBox::question(this, "Promote", "Promote?",
					    QMessageBox::Yes | QMessageBox::Default,
					    QMessageBox::No);
	    if (ret == QMessageBox::Yes)
	      mv = promote_move;
	  }
	}
      }
      if (mv.isNormal())
	move(mv);
    }
    selectedPiece = osl::Piece::EMPTY();
  }
  setCursor(QCursor());
  update();
}


void gpsshogi::gui::
Board::move(osl::Move m)
{
  osl::ApplyMoveOfTurn::doMove(state, m);
  emit moved(m);
  emit statusChanged();
  update();
}

void gpsshogi::gui::
Board::setState(osl::state::SimpleState sstate)
{
  if (!(state == sstate))
  {
    state = sstate;
    update();
    emit statusChanged();
  }
}

void gpsshogi::gui::
Board::setView(bool sente)
{
  senteView = sente;
  update();
}

void gpsshogi::gui::
Board::toggleOrientation()
{
  senteView = !senteView;
  update();
}

QPoint gpsshogi::gui::
Board::positionToPoint(osl::Position position)
{
  int x = position.x();
  int y = position.y();
  assert (1 <= x &&  x <= 9);
  assert (1 <= y &&  y <= 9);
  if (!senteView)
  {
    x = 10 - x;
    y = 10 - y;
  }
  return QPoint(STAND_SIZE + BOX_SIZE * (9 - x),
		BOX_SIZE * (y - 1));
}
