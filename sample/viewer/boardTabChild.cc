#include "boardTabChild.h"

#include "gpsshogi/gui/board.h"

BoardTabChild::BoardTabChild(QWidget *parent, const char *name)
 : TabChild(parent, name), initialState(osl::HIRATE)
{
  board = new gpsshogi::gui::Board(initialState, this);
  connect(board, SIGNAL(statusChanged()),
	  this, SIGNAL(statusChanged()));
}


void BoardTabChild::toInitialState()
{
  board->setState(initialState);
}

osl::Player BoardTabChild::turn() const
{
  return board->getState().getTurn();
}

const osl::state::SimpleState& BoardTabChild::getState() const
{
  return board->getState();
}

void BoardTabChild::toggleOrientation()
{
  board->toggleOrientation();
}
