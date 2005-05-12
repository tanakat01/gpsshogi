#include "gpsshogi/gui/util.h"
#include <string>

QString gpsshogi::gui::
Util::getKanjiPiece(osl::Ptype p)
{
  static const std::string kanjiPiece[] =
    {"", "", "と", "杏", "圭", "全", "馬", "竜", "玉", "金", "歩", "香",
     "桂", "銀", "角", "飛"};
  return QString::fromUtf8(kanjiPiece[p].c_str(), kanjiPiece[p].length());
}

QString gpsshogi::gui::
Util::moveToString(osl::Move m)
{
  static const std::string kanjiNumber[] =
    {"零", "一", "二", "三", "四", "五", "六", "七", "八", "九"};
  static const std::string kanjiPlayer[] = {"▲", "△"};
  if (m.isPass())
    return "PASS";
  const osl::Position pos = m.to();
  const osl::Position fromPos = m.from();
  const std::string player = kanjiPlayer[playerToIndex(m.player())];

  QString result = QString::fromUtf8(player.c_str(), player.length());
  result.append(QString("%1%2%3").arg(pos.x())
		.arg(QString::fromUtf8(kanjiNumber[pos.y()].c_str()))
		.arg(Util::getKanjiPiece(m.ptype())));

  if (fromPos.isOnBoard())
  {
    result.append(QString(" (%1%2)").
		  arg(fromPos.x()).
		  arg(QString::fromUtf8(kanjiNumber[fromPos.y()].c_str())));
  }
  return result;
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
