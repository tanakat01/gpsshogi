/* kanjiPrintColor.cc
 */
#include "kanjiPrintColor.h"
#include "osl/ptype.h"
#include "osl/pieceStand.h"
#include "osl/move.h"
#include <iostream>

/**
 * Black       0;30     Dark Gray     1;30
   Blue        0;34     Light Blue    1;34
   Green       0;32     Light Green   1;32
   Cyan        0;36     Light Cyan    1;36
   Red         0;31     Light Red     1;31
   Purple      0;35     Light Purple  1;35
   Brown       0;33     Yellow        1;33
   Light Gray  0;37     White         1;37
 */
void escColSet( )
{
   printf( "\033[1;34m");// , col ) ; //Ê¸»ú¤ÎÂ°À­¤ò¥»¥Ã¥È¤¹¤ë
}
void escColReSet()
{
   printf( "\033[0m");
}

osl::gpsshell::KanjiPrintColor::
KanjiPrintColor(std::ostream& o) : os(o)
{
}

osl::gpsshell::KanjiPrintColor::
~KanjiPrintColor()
{
}

namespace osl
{
  namespace
  {
    const size_t NumKanjis = PTYPEO_MAX - PTYPEO_MIN+2;
    const char kanjiPieces[NumKanjis][3] = 
    {
      // ¸å¼ê
      "¡¦", "+E",
      // "¤È", "°É", "·½", "Á´", "ÇÏ", "Î¶", "¶Ì", "¶â", "Êâ", "¹á", "·Ë", "¶ä", "³Ñ", "Èô", 
      "§¯", "§­"/*"§½"*/, "§«"/*"§»"*/, "§©" /*"§¹"*/, "§¥", "§£", "§¡", "§§", "§®", "§¬", "§ª", "§¨", "§¤", "§¢", 
      // Àè¼ê
      "¡¦", "+E",
      "¤È", "°É", "·½", "Á´", "ÇÏ", "Î¶", "¶Ì", "¶â", "Êâ", "¹á", "·Ë", "¶ä", "³Ñ", "Èô", 
    };
    const char kanjiSuji[10][3] = {"", "£±", "£²", "£³", "£´", "£µ", "£¶", "£·", "£¸", "£¹"};
    const char kanjiDan[10][3]  = {"", "°ì", "Æó", "»°", "»Í", "¸Þ", "Ï»", "¼·", "È¬", "¶å"};
  } // anonymous namespace
} // namespace osl

const char *osl::gpsshell::KanjiPrintColor::kanji(PtypeO ptypeo)
{
  const size_t index = ptypeo -PTYPEO_MIN;
  assert(index < NumKanjis);
  return kanjiPieces[index];
}

void osl::gpsshell::KanjiPrintColor::
print(const SimpleState& state, const osl::Move& last_move)
{
  os << "¸å¼ê»ý¶ð ";
  for (unsigned int i=0; i<PieceStand::order.size(); ++i)
  {
    const Ptype ptype = PieceStand::order[i];
    const int count = state.countPiecesOnStand(WHITE, ptype);
    if (count)
      os << kanji(newPtypeO(BLACK, ptype))
	 << count << " ";
  }
  os << std::endl;  
  os << std::endl;  

  for(int x=9;x>0;x--)
  {
    os << kanjiSuji[x];
  }
  os << std::endl;  

  for(int y=1;y<=9;y++){
    // os << 'P' << y;  
    for(int x=9;x>0;x--){
      const PtypeO ptypeo = state.getPieceOnBoard(Position(x,y)).ptypeO();
      // if (isPiece(ptypeo)) {
      //   Player owner = getOwner(ptypeo);
      //   if (owner == WHITE)
      //     escColSet();
      //   os << kanji(ptypeo);
      //   if (owner == WHITE)
      //     escColReSet();
      // } else { // empty space
      //   os << kanji(ptypeo);
      // }
      if (!last_move.isInvalid() && last_move.to() == Position(x,y))
      {
        escColSet();
        os << kanji(ptypeo);
        escColReSet();
      }
      else
      {
        os << kanji(ptypeo);
      }
    }
    os << kanjiDan[y];
    os << std::endl;
  }
  // »ý¤Á¶ð¤ÎÉ½¼¨
  os << std::endl;
  os << "Àè¼ê»ý¶ð ";
  for (unsigned int i=0; i<PieceStand::order.size(); ++i)
  {
    const Ptype ptype = PieceStand::order[i];
    const int count = state.countPiecesOnStand(BLACK, ptype);
    if (count)
      os << kanji(newPtypeO(BLACK, ptype))
	 << count << " ";
  }
  os << std::endl;  
  os << state.getTurn() << std::endl;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
