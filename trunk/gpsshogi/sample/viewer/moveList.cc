#include "moveList.h"

#include "osl/apply_move/applyMove.h"
#include "gpsshogi/gui/util.h"

MoveList::MoveList(QWidget *parent, const char *name, WFlags flags)
  : QListBox(parent, name, flags), state(osl::state::SimpleState(osl::HIRATE))
{
  connect(this, SIGNAL(selected(int)), SLOT(update(int)));
}

void MoveList::update(int index)
{
  osl::state::SimpleState newState(state);
  for (int i = 0; i <= index; i++)
  {
    osl::ApplyMoveOfTurn::doMove(newState, moves[i]);
  }
  emit selected(newState);
}

void MoveList::setState(const osl::state::SimpleState& initialState,
			const osl::vector<osl::Move>& m)
{
  clear();
  state = initialState;
  moves = m;
  for (unsigned int i = 0; i < m.size(); i++)
  {
    insertItem(new QListBoxText(gpsshogi::gui::Util::moveToString(m[i])));
  }
}
