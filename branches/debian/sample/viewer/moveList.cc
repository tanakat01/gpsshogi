#include "moveList.h"

#include "osl/apply_move/applyMove.h"
#include "gpsshogi/gui/util.h"

MoveList::MoveList(QWidget *parent, const char *name, WFlags flags)
  : QListBox(parent, name, flags), state(osl::state::SimpleState(osl::HIRATE))
{
}

size_t MoveList::numMoves() const
{
  return moves.size();
}

osl::Move MoveList::getMove(unsigned int n) const
{
  if (n < moves.size())
    return moves[n];
  else
    return osl::Move::INVALID();
}

int MoveList::getTime(unsigned int n) const
{
  if (n < timeList.size())
    return timeList[n];
  else
    return 0;
}

void MoveList::setState(const osl::state::SimpleState& initialState,
			const osl::vector<osl::Move>& m,
			const osl::vector<int>& t)
{
  clear();
  state = initialState;
  moves = m;
  timeList = t;
  for (unsigned int i = 0; i < m.size(); i++)
  {
    QString moveNumber;
    moveNumber.sprintf("%3d  ", i + 1);
    insertItem(new QListBoxText(moveNumber
				+ gpsshogi::gui::Util::moveToString(m[i])
				+ ",          " + QString("%1").arg(t[i])));
  }
}

void MoveList::pushMove(osl::Move move)
{
  moves.push_back(move);
  int time = 1;
  timeList.push_back(time);

  QString moveNumber;
  moveNumber.sprintf("%3d  ", moves.size());
  insertItem(new QListBoxText(moveNumber
			      + gpsshogi::gui::Util::moveToString(move)
			      + ",          " + QString("%1").arg(time)));
}
