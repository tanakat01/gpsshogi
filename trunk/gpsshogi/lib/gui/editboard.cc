#include "gpsshogi/gui/editboard.h"
#include "gpsshogi/gui/util.h"
#include "osl/record/csa.h"
#include <qpopupmenu.h>
#include <qcursor.h>
#include <qmessagebox.h>
#include <qpainter.h>
#include <qimage.h>
#include <qlabel.h>
#include <qbitmap.h>
#include <qfiledialog.h>
#include <qscrollview.h>
#include <qfile.h>

#include <iostream>

const int RESET_X = 10;
const int IMAGE_X = 220;
const int TURN_X = 300;
const int SUB_STAND_X = 380;
const int ADD_STAND_X = 440;

const int BUTTONS_Y = 400;
const int BUTTONS_SIZE = 60;

/* ShowPicture
 *  画像を表示し，その
 */
class ShowPicture : public QDialog
{
public:
  ShowPicture(QWidget *parent,
	      const char *name,
	      const QString file,
	      QRect& area)
    : QDialog(parent, name),
      area(area)
  {
    pixmap.load(file);
    setMinimumSize(pixmap.width(), pixmap.height());
  }

  void paintEvent(QPaintEvent *)
  {
    bitBlt(this, 0, 0, &pixmap, 0, 0, width(), height());
    QPainter painter(this);

    painter.setPen(QPen(red, 1, Qt::DotLine));
    painter.drawRect(area);
  }
  void mousePressEvent(QMouseEvent *e)
  {
    area.setTopLeft(e->pos());
  }

  void mouseReleaseEvent(QMouseEvent *e)
  {
    area.setBottomRight(e->pos());
    if (QMessageBox::question(this, "Crop Area", "Is this the correct area?",
			      QMessageBox::Ok | QMessageBox::Default,
			      QMessageBox::Cancel | QMessageBox::Escape))
    {
      accept();
    }
  }

  void mouseMoveEvent(QMouseEvent *e)
  {
    area.setBottomRight(e->pos());
    update();
  }

private:
  QPixmap pixmap;
  QRect& area;
};

gpsshogi::gui::EditBoard::
EditBoard(osl::state::SimpleState state,
	  QWidget *parent)
  : Board(state, parent)
{
  for (int i = 0; i < 40; i++)
  {
    initial_pieces[i] = state.getPieceOf(i);
  }
}

void gpsshogi::gui::EditBoard::
reset()
{
  state.init();
  for (int i = 0; i < 40; i++)
  {
    state.setPiece(initial_pieces[i].owner(),
		   initial_pieces[i].position(),
		   initial_pieces[i].ptype());
  }
}

void gpsshogi::gui::EditBoard::
readPict()
{
  QString s = QFileDialog::getOpenFileName("",
					   "Images (*.png *.xpm *.jpg *.JPG)",
					   this);
  QImage image;
  if (FALSE == image.load(s)) return;

  /* 画像を表示し，どの部分を切り出すか選んでもらう.
   */
  QRect area;
  ShowPicture sp(this, "", s, area);
  sp.exec();

  int o_width = area.width();
  double h_ratio = o_width / 360.0;
  int n_left = (int)(-80 * h_ratio) + area.left();
  int n_width = (int)(520 * h_ratio);

  int o_height = area.height();
  double v_ratio = o_height / 360.0;
  int n_top = area.top();
  int n_height = (int)(520 * v_ratio);

  image = image.copy(n_left, n_top, n_width, n_height);
  image.setAlphaBuffer(TRUE);
  image.convertDepth(32);

  //TODO decect pieces here

  /* 0xc0 を閾値にしたフィルタにかける.
   */
  for (int y = 0; y < image.height(); y++)
  {
    for (int x = 0; x < image.width(); x++)
    {
      QRgb rgb = image.pixel(x, y);

      if (qRed(rgb) > 0xc0 &&
	  qGreen(rgb) > 0xc0 &&
	  qBlue(rgb) > 0xc0)
      {
	image.setPixel(x, y, qRgba(0xff, 0xff, 0xff, 0x0));
      }
      else
      {
	image.setPixel(x, y, qRgba(0x00, 0xff, 0x00, 0x50));
      }
    }
  }
  image = image.smoothScale(width(), height());
  background.convertFromImage(image, 0);
}

osl::Ptype gpsshogi::gui::EditBoard::
get_ptype(osl::Player& player,
	  bool to_stand)
{
  static const osl::Ptype ptype_list[] =
    {
      osl::PAWN,    osl::LANCE,    osl::KNIGHT,    osl::SILVER,
      osl::GOLD,    osl::BISHOP,    osl::ROOK,    osl::KING
    };

  QPopupMenu menu(this);
  for (int i = 0; i < 8; i++)
  {
    const osl::Ptype ptype = ptype_list[i];
    QPopupMenu *child = new QPopupMenu(&menu);

    if (to_stand)
    {
      menu.insertItem(Util::getKanjiPiece(ptype), ptype * 2);
    }
    else
    {
      child->insertItem(pieceToImage(osl::BLACK, ptype), ptype * 2);
      child->setItemEnabled(ptype * 2, available(osl::BLACK, ptype));
      child->insertItem(pieceToImage(osl::WHITE, ptype), ptype* 2 + 1);
      child->setItemEnabled(ptype * 2 + 1, available(osl::WHITE, ptype));
      if (osl::canPromote(ptype))
      {
	const osl::Ptype pptype = osl::promote(ptype);
	child->insertItem(pieceToImage(osl::BLACK, pptype), pptype * 2);
	child->setItemEnabled(pptype * 2, available(osl::BLACK, pptype));
	child->insertItem(pieceToImage(osl::WHITE, pptype), pptype * 2 + 1);
	child->setItemEnabled(pptype * 2 + 1, available(osl::WHITE, pptype));
      }
      menu.insertItem(Util::getKanjiPiece(ptype), child);
    }
  }

  int ret = menu.exec(QCursor::pos());
  player = (osl::Player)-(ret % 2);
  ret /= 2;

  return (osl::Ptype)(ret);
}


bool gpsshogi::gui::EditBoard::
available(osl::Player player,
	  osl::Ptype ptype) const
{
  if (ptype == osl::KING)
  {
    return state.hasPieceOnStand(player, ptype);
  }

  if (!state.hasPieceOnStand(osl::WHITE, ptype))
  {
    return false;
  }

  return true;
}

void gpsshogi::gui::EditBoard::
mousePressEvent(QMouseEvent *e)
{
  const int x = e->x();
  const int y = e->y();

  osl::Position pos = getPosition(x, y);
  osl::Piece piece = state.getPieceAt(pos);

  if (!pos.isPieceStand())
  {
    if (!piece.isEmpty())
    {
      /* 駒のあるマスが選ばれた(削除するか？).
       */
      QPopupMenu menu(this);
      menu.insertItem("Remove", 1);
      menu.insertItem("Cancel", 0);
      
      int ret = menu.exec(QCursor::pos());
      
      if (1 == ret)
      {
	remove_piece(piece);
      }
    }
    else
    {
      /* 盤面上の空のマスが選ばれた.
       */
      osl::Player player;
      osl::Ptype ptype;
      ptype = get_ptype(player, false);
      
      if (osl::isPiece(ptype))
      {
	place_piece(player, pos, ptype);
      }
    }
  }
  else if (y >= BUTTONS_Y && y <= BUTTONS_Y + BUTTONS_SIZE)
  {
    /* 下のメニューが選ばれた.
     *  TODO ださいのでここらあたりは全部 public slot へ
     */
    if (x >= RESET_X && x <= RESET_X + BUTTONS_SIZE)
    {
      /* リセット.
       */
      if (QMessageBox::Ok ==
	  QMessageBox::warning(this, "Confirm", "Reset Board?",
			       QMessageBox::Ok, QMessageBox::Cancel))
      {
	reset();
      }
    }
    else if (x >= TURN_X && x <= TURN_X + BUTTONS_SIZE)
    {
      /* 手番の入れ替え.
       */
      state.changeTurn();
    }
    else if (x >= IMAGE_X && x <= IMAGE_X + BUTTONS_SIZE)
    {
      /* 背景画像の読み取り.
       */
      readPict();
    }
    else if (x >= SUB_STAND_X && x <= SUB_STAND_X + BUTTONS_SIZE)
    {
      /* 先手の持駒を後手の駒台へ戻す.
       */
      osl::Player player;
      osl::Ptype ptype = get_ptype(player, true);

      if (isPiece(ptype))
      {
	for (int i = 0; i < 40; i++)
	{
	  osl::Piece piece = state.getPieceOf(i);
	  if (piece.owner() == osl::BLACK &&
	      piece.ptype() == ptype &&
	      !piece.isOnBoard())
	  {
	    remove_piece(piece);
	    return;
	  }
	}
	//not removed
      }
      return;
    }
    else if (x >= ADD_STAND_X && x <= ADD_STAND_X + BUTTONS_SIZE)
    {
      /* 先手の駒台へ駒を加える.
       */
      osl::Player player;
      osl::Ptype ptype = get_ptype(player, true);
      if (isPiece(ptype))
      {
	place_piece(osl::BLACK, pos, ptype);
      }
    }
  }
  update();
}

void gpsshogi::gui::EditBoard::
paintEvent(QPaintEvent *pe)
{
  Board::paintEvent(pe);

  QPixmap pixmap(width(), height());
  bitBlt(&pixmap, 0, 0, this, 0, 0, width(), height());

  QPainter painter(&pixmap);

  {
    QBrush brush(green);
    painter.fillRect(IMAGE_X, BUTTONS_Y, BUTTONS_SIZE, BUTTONS_SIZE, brush);
    painter.setPen(black);
    painter.drawText(IMAGE_X, BUTTONS_Y + BUTTONS_SIZE, "IMAGE");
  }

  {
    QBrush brush(yellow);
    painter.fillRect(RESET_X, BUTTONS_Y, BUTTONS_SIZE, BUTTONS_SIZE, brush);
    painter.setPen(black);
    painter.drawText(RESET_X, BUTTONS_Y + BUTTONS_SIZE, "RESET");
  }

  {
    if (state.getTurn() == osl::BLACK)
    {
      QBrush brush(darkGray);
      painter.fillRect(TURN_X, BUTTONS_Y, BUTTONS_SIZE, BUTTONS_SIZE, brush);
      painter.setPen(black);
      painter.drawText(TURN_X, BUTTONS_Y + BUTTONS_SIZE, "BLACK");
    }
    else
    {
      QBrush brush(lightGray);
      painter.fillRect(TURN_X, BUTTONS_Y, BUTTONS_SIZE, BUTTONS_SIZE, brush);
      painter.setPen(black);
      painter.drawText(TURN_X, BUTTONS_Y + BUTTONS_SIZE, "WHITE");
    }
  }

  {
    QBrush brush(white);
    painter.fillRect(SUB_STAND_X, BUTTONS_Y, BUTTONS_SIZE, BUTTONS_SIZE, brush);
    painter.setPen(black);
    painter.drawText(SUB_STAND_X, BUTTONS_Y + BUTTONS_SIZE, "Sub");
  }

  {
    QBrush brush(black);
    painter.fillRect(ADD_STAND_X, BUTTONS_Y, BUTTONS_SIZE, BUTTONS_SIZE, brush);
    painter.setPen(white);
    painter.drawText(ADD_STAND_X, BUTTONS_Y + BUTTONS_SIZE, "Add");
  }

  bitBlt(this, 0, 0, &pixmap, 0, 0, width(), height());
  bitBlt(this, 0, 0, &background, 0, 0, width(), height());
}

void gpsshogi::gui::EditBoard::
remove_piece(osl::Piece piece)
{
  osl::Piece pieces[40];

  for (int i = 0; i < 40; i++)
  {
    osl::Piece piece = state.getPieceOf(i);
    pieces[i] = piece;
  }

  osl::Player player = osl::WHITE;
  if (piece.ptype() == osl::KING)
  {
    player = piece.owner();
  }

  piece = osl::Piece(player,
		     piece.ptype(),
		     piece.number(),
		     osl::Position());

  pieces[piece.number()] = piece;

  state.init();
  for (int i = 0; i < 40; i++)
  {
    state.setPiece(pieces[i].owner(),
		   pieces[i].position(),
		   pieces[i].ptype());
  }
}

void gpsshogi::gui::EditBoard::
place_piece(osl::Player player,
	    osl::Position pos,
	    osl::Ptype ptype)
{
  osl::Piece pieces[40];

  bool placed = false;
  const osl::Player current_owner = ((ptype == osl::KING)
				     ? player : osl::WHITE);
  for (int i = 0; i < 40; i++)
  {
    osl::Piece piece = state.getPieceOf(i);
    if (!placed &&
	piece.owner() == current_owner &&
	piece.ptype() == unpromote(ptype) &&
	!piece.isOnBoard())
    {
      pieces[i] = osl::Piece(player, ptype, i, pos);
      placed = true;
    }
    else
    {
      pieces[i] = piece;
    }
  }

  if (!placed)
  {
    QMessageBox::warning(this, "Invalid", "Failed to place piece.",
			 QMessageBox::Ok, 0);
    return;
  }

  state.init();

  for (int i = 0; i < 40; i++)
  {
    state.setPiece(pieces[i].owner(),
		   pieces[i].position(),
		   pieces[i].ptype());
  }
}

const QPixmap gpsshogi::gui::
EditBoard::pieceToImage(osl::Player owner,
			osl::Ptype ptype) const
{
  const osl::Piece piece(owner, ptype, 0, osl::Position::STAND());
  return Board::pieceToImage(piece);
}
