#include "osl/record/usi.h"
#include "osl/record/kanjiPrint.h"
#include "osl/state/simpleState.h"
#include "osl/pieceStand.h"
#include <Magick++.h> 
#include <boost/scoped_ptr.hpp>
#include <boost/shared_ptr.hpp>
#include <iostream>
#include <string>
#include <sstream>

/*
 * The encoding of this file must be UTF-8 since ImageMagic requires so.
 */

using namespace osl;

typedef boost::shared_ptr<Magick::Image> ImagePtr;

std::string kanji(const PtypeO& ptypeO);
std::string kanjiNumber(const int n);

class BoardImage
{
private:
  const SimpleState state;
  double scale;
  double image_width;
  double image_height;
  double board_origin_x;
  double board_origin_y;
  double board_width;
  double board_hegiht;
  double cell_width;
  double cell_height;
  boost::scoped_ptr<Magick::Image> image;
public:
  explicit BoardImage(const SimpleState& state)
    : state(state) 
  {
    scale = 1.1; // width-height ratio of the board
    image_width  = 297.0;
    image_height = image_width*scale;
    board_origin_x = image_width*0.2;
    board_origin_y = board_origin_x*scale;
    board_width  = image_width - board_origin_x*2.0;
    board_hegiht = board_width*scale;
    cell_width   = board_width/9.0;
    cell_height  = cell_width*scale;
  }
  std::string blackStand() const;
  std::string whiteStand() const;
  void draw();
};

class PieceImage
{
private:
  const double dpi; /// dot per inch
  const double cell_width;
  const double cell_height;
  const double scale; // ratio: cell_width to cell_hight
public:
  explicit PieceImage(const double cell_width, const double scale)
    : dpi(72.0), cell_width(cell_width), scale(scale), cell_height(cell_width*scale) {}
  ImagePtr image(const PtypeO& ptypeO) const;
  ImagePtr image(const std::string& s) const;
};

std::string 
kanjiNumber(const int n)
{
  switch(n)
  {
    case 1: return "一";
    case 2: return "二";
    case 3: return "三";
    case 4: return "四";
    case 5: return "五";
    case 6: return "六";
    case 7: return "七";
    case 8: return "八";
    case 9: return "九";
    case 10: return "十";
    case 11: return "十一";
    case 12: return "十二";
    case 13: return "十三";
    case 14: return "十四";
    case 15: return "十五";
    case 16: return "十六";
    case 17: return "十七";
    case 18: return "十八";
    default: assert(false); return "";
  }
  assert(false);
  return "";
}

std::string 
kanji(const PtypeO& ptypeO)
{
  switch(getPtype(ptypeO))
  {
    case PAWN:    return "歩";
    case LANCE:   return "香";
    case KNIGHT:  return "桂";
    case SILVER:  return "銀";
    case BISHOP:  return "角";
    case ROOK:    return "飛";
    case PPAWN:   return "と";
    case PLANCE:  return "杏";
    case PKNIGHT: return "圭";
    case PSILVER: return "全";
    case PBISHOP: return "馬";
    case PROOK:   return "龍";
    case GOLD:    return "金";
    case KING:
      if (getOwner(ptypeO) == BLACK)            
        return "玉";
      else
        return "王";
    default:      assert(false); return "";
  }
  assert(false);
  return "";
}

ImagePtr
PieceImage::image(const PtypeO& ptypeO) const
{
  const std::string kanji_piece = kanji(ptypeO);
  ImagePtr piece = image(kanji_piece);
  if (getOwner(ptypeO) == WHITE)
    piece->rotate(180);
  return piece;
}

ImagePtr
PieceImage::image(const std::string& s) const
{
  // 大きな画像で描画し縮小する（文字つぶれ対策）
  const static double a_scale  = 3.0;
  const double an_image_width  = cell_width*a_scale;
  const double an_image_height = an_image_width*scale;

  ImagePtr piece(
    new Magick::Image(Magick::Geometry(an_image_width, an_image_height),
                      Magick::Color("white")));
  piece->strokeAntiAlias(true);
  piece->strokeColor("black");
  piece->strokeWidth(0.1);
  piece->font("VLGothic"); // VLGothic or DejimaMincho
  const int font_size = cell_width * a_scale / dpi * 72.0; /// 1 point = 1/72 inchi
  piece->fontPointsize(font_size);
  piece->density(Magick::Geometry(dpi, dpi));
  piece->annotate(s, Magick::CenterGravity);
  piece->resize(Magick::Geometry(cell_width*0.83, cell_height*0.83));
  return piece;
}

/* ===== BoardImage ===== */

std::string
BoardImage::blackStand() const
{
  std::ostringstream os;
  os << "▲先手　";
  for (unsigned int i=0; i<PieceStand::order.size(); ++i)
  {
    const Ptype ptype = PieceStand::order[i];
    const int count = state.countPiecesOnStand(BLACK, ptype);
    if (count)
      os << kanji(newPtypeO(BLACK, ptype))
	 << kanjiNumber(count);
  }
  return os.str();
}

std::string
BoardImage::whiteStand() const
{
  std::ostringstream os;
  os << "△後手　";
  for (unsigned int i=0; i<PieceStand::order.size(); ++i)
  {
    const Ptype ptype = PieceStand::order[i];
    const int count = state.countPiecesOnStand(WHITE, ptype);
    if (count)
      os << kanji(newPtypeO(WHITE, ptype))
	 << kanjiNumber(count);
  }
  return os.str();
}

void
BoardImage::draw()
{
  image.reset(new Magick::Image(Magick::Geometry(image_width, image_height), 
                                Magick::Color("white")));

  image->strokeAntiAlias(true);
  image->strokeColor("black");
  image->fillColor("white");

  // frame
  image->strokeWidth(2);
  image->draw(Magick::DrawableRectangle(board_origin_x, board_origin_y,
                                        board_origin_x + board_width,
                                        board_origin_y + board_hegiht));
  image->strokeWidth(1);
  // vertical lines
  for (int i=1; i<9; ++i)
  {
    const int x0 = board_origin_x + cell_width*i;
    const int y0 = board_origin_y;
    const int x1 = x0;
    const int y1 = board_origin_y + board_hegiht;
    image->draw(Magick::DrawableLine(x0, y0, x1, y1));
  }
  // horizontal lines
  for (int i=1; i<9; ++i)
  {
    const int x0 = board_origin_x;
    const int y0 = board_origin_y + cell_height*i;
    const int x1 = x0 + board_width;
    const int y1 = y0;
    image->draw(Magick::DrawableLine(x0, y0, x1, y1));
  }
  // pieces on the board
  for (int i=0; i<40; ++i)
  {
    const Piece p = state.getPieceOf(i);
    const Position pos = p.position();
    const double x0 = board_origin_x + cell_width*(9-pos.x());// + cell_width*0.5;
    const double y0 = board_origin_y + cell_height*(pos.y()-1);// + cell_height*0.5;
    PieceImage pieceImage(cell_width, scale);
    ImagePtr piece = pieceImage.image(p.ptypeO());
    image->composite(*piece, x0+2.5, y0+2.5*scale, Magick::OverCompositeOp);
  }
  // pieces on stands
  const std::string black_stands = blackStand();
  for (int i=0; i<black_stands.size()/3; ++i)
  {
    // UTF-8: each string is of 3-byte size
    const std::string s(black_stands.substr(i*3, 3));
    PieceImage pieceImage(cell_width*0.8, scale);
    ImagePtr piece = pieceImage.image(s);
    const double x0 = board_origin_x + cell_width*10;
    const double y0 = board_origin_y + piece->size().height()*i;
    image->composite(*piece, x0, y0, Magick::OverCompositeOp);
  }
  const std::string white_stands = whiteStand();
  for (int i=0; i<white_stands.size()/3; ++i)
  {
    // UTF-8: each string is of 3-byte size
    const std::string s(white_stands.substr(i*3, 3));
    PieceImage pieceImage(cell_width*0.8, scale);
    ImagePtr piece = pieceImage.image(s);
    const double x0 = board_origin_x - cell_width;
    const double y0 = board_origin_y + board_hegiht - piece->size().height()*(i+1);
    piece->rotate(180);
    image->composite(*piece, x0, y0, Magick::OverCompositeOp);
  }
  image->display( );
}

int toState(const std::string& src, SimpleState& state)
{
  record::usi::parseBoard(src, state);
  return 0;
}

int main(int argc, char* argv[])
{
  SimpleState state(HIRATE);
  BoardImage bi(state);
  bi.draw();

  return 0;

  while (true)
  {
    std::string s;
    getline(std::cin, s);
    if (s.empty())
      break;
    std::cout << s << std::endl;
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
