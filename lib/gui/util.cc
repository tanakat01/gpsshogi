#include "gpsshogi/gui/util.h"
#include <string>

QString gpsshogi::gui::
Util::getKanjiPiece(osl::Ptype p)
{
  std::string kanjiPiece[] =
    {"", "", "と", "杏", "圭", "全", "馬", "竜", "玉", "金", "歩", "香",
     "桂", "銀", "角", "飛"};
  return QString::fromUtf8(kanjiPiece[p].c_str(), kanjiPiece[p].length());
}

QString gpsshogi::gui::
Util::moveToString(osl::Move m)
{
  if (m.isPass())
    return "PASS";
  const osl::Position pos = m.to();
  const osl::Position fromPos = m.from();
  std::string kanjiNumber[] =
    {"零", "一", "二", "三", "四", "五", "六", "七", "八", "九"};

  QString to = QString("%1%2%3").arg(pos.x()).
    arg(QString::fromUtf8(kanjiNumber[pos.y()].c_str())).
    arg(Util::getKanjiPiece(m.ptype()));

  if (fromPos.isOnBoard())
    return to + QString(" (%1%2)").
      arg(fromPos.x()).
      arg(QString::fromUtf8(kanjiNumber[fromPos.y()].c_str()));
  else
    return to;
}
