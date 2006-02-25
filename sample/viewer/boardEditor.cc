#include "boardEditor.h"
#include "moveList.h"

#include "gpsshogi/gui/util.h"

#include "osl/apply_move/applyMove.h"
#include <qlayout.h>
#include <qlabel.h>
#include <qpushbutton.h>

#include <iostream>

using gpsshogi::gui::Util;

/* ======================================================================
 * BoardEditor
 */
BoardEditor::
BoardEditor(QWidget *parent, const char *name)
  : BoardAndListTabChild(parent, name), index(0)
{
  initialState.setPiece(osl::BLACK, osl::Position(), osl::KING);
  initialState.setPieceAll(osl::WHITE);
  editBoard = new gpsshogi::gui::EditBoard(initialState, this);
  moveList = new MoveList(this);
  copy_board = new QPushButton( "<--COPY--", this);

  QHBoxLayout *main_layout = new QHBoxLayout(this);
  main_layout->addWidget(moveList);
  main_layout->addWidget(board);
  main_layout->addWidget(copy_board);
  main_layout->addWidget(editBoard);

  QObject::connect(copy_board, SIGNAL(clicked()),
		   SLOT(do_copy()));
  QObject::connect(board, SIGNAL(moved(osl::Move)),
		   SLOT(get_move(osl::Move)));
}

void BoardEditor::forward()
{
  if (index < moveList->numMoves())
    index++;

  updateState();
}

void BoardEditor::backward()
{
  if (index > 0)
    index--;

  updateState();
}

void BoardEditor::updateState()
{
  osl::state::SimpleState state(initialState);
  for (unsigned int i = 0; i < index; i++)
  {
    osl::ApplyMoveOfTurn::doMove(state, moveList->getMove(i));
  }
  board->setState(state);
}

void BoardEditor::toLastState()
{
  index = moveList->numMoves();
  updateState();
}

int BoardEditor::moveCount() const
{
  return index;
}

osl::state::SimpleState BoardEditor::
getStateAndMovesToCurrent(osl::stl::vector<osl::Move> &moves)
{
  moves.reserve(index);
  for (unsigned int i = 0; i < index; i++)
    moves.push_back(moveList->getMove(i));
  
  return initialState;
}

void BoardEditor::do_copy()
{
  initialState = editBoard->getState();
  board->setState(initialState);
  moveList->clear();
  index = 0;
}

void BoardEditor::get_move(osl::Move move)
{
  std::cerr << "got" << move << "\n";
  moveList->pushMove(move);
  index++;
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
