#include "kifuViewer.h"
#include "moveList.h"
#include "gpsshogi/gui/board.h"
#include "osl/record/csaRecord.h"

#include <qlayout.h>

KifuViewer::KifuViewer(QWidget *parent, const char *name)
  : TabChild(parent, name),
    initialState(osl::state::SimpleState(osl::HIRATE)),
    index(-1)
{
  board = new gpsshogi::gui::Board(osl::state::SimpleState(osl::HIRATE), this);
  list = new MoveList(this);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(list);
  mainLayout->addWidget(board);

  connect(list, SIGNAL(selected(osl::state::SimpleState)),
	  board, SLOT(setState(osl::state::SimpleState)));
}

void KifuViewer::forward()
{
  if (list->count() > 0
      && index < (int)list->count() - 1) // silence compiler
    list->update(++index);
}

void KifuViewer::backward()
{
  if (index >= 0)
    list->update(--index);
}

void KifuViewer::toInitialState()
{
  index = -1;
  list->update(index);
}

void KifuViewer::open(const std::string& filename)
{
  osl::record::csa::CsaFile csaFile(filename);

  initialState = csaFile.getInitialState();
  osl::vector<osl::Move> moves = csaFile.getRecord().getMoves();
  board->setState(initialState);
  list->setState(initialState, moves);
  index = -1;
}

const osl::state::SimpleState& KifuViewer::getState() const
{
  return board->getState();
}

void KifuViewer::toggleOrientation()
{
  board->toggleOrientation();
}

osl::Player KifuViewer::turn() const
{
  return board->getState().getTurn();
}
