#include "kifuViewer.h"
#include "moveList.h"

#include "gpsshogi/gui/board.h"

#include "osl/record/csaRecord.h"
#include "osl/record/kisen.h"
#include "osl/apply_move/applyMove.h"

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

  connect(list, SIGNAL(selected(int)),
	  this, SLOT(updateIndex(int)));
  connect(board, SIGNAL(moved(osl::Move)),
	  this, SLOT(boardMoved(osl::Move)));
  connect(board, SIGNAL(statusChanged()),
	  this, SIGNAL(statusChanged()));
}

void KifuViewer::forward()
{
  if (index >= (int) list->numMoves())
    return;

  osl::Move move = list->getMove(++index);

  if (!move.isPass())
  {
    list->setSelected(index, true);
    list->ensureCurrentVisible();
    board->move(move);
  }
}

void KifuViewer::backward()
{
  if (index < 0)
    return;
  updateStateToIndex(--index);
  list->setSelected(index, true);
  list->ensureCurrentVisible();
}

void KifuViewer::toInitialState()
{
  index = -1;
  board->setState(initialState);
}

void KifuViewer::updateStateToIndex(int n)
{
  if (n < (int)list->numMoves())
  {
    osl::state::SimpleState state(initialState);
    for (int i = 0; i <= n; i++)
    {
      osl::ApplyMoveOfTurn::doMove(state, list->getMove(i));
    }
    board->setState(state);
  }
}

void KifuViewer::boardMoved(osl::Move move)
{
  if (move == list->getMove(index + 1))
  {
    index++;
  }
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


void KifuViewer::open(const std::string& filename, int index)
{
  osl::record::KisenFile kisenFile(filename);

  initialState = kisenFile.getInitialState();
  osl::vector<osl::Move> moves = kisenFile.getMoves(index);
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
