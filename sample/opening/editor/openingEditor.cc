#include <qlayout.h>

#include "openingEditor.h"
#include "movelist.h"
#include "moveHist.h"
#include "board.h"
#include "osl/record/compactBoard.h"
#include "osl/applyMove.h"
#include "util.h"

OpeningEditor::OpeningEditor(QWidget *parent, const char *name)
  : QWidget(parent, name)
{
  editor = new Editor("../opening");
  osl::SimpleState initialState(osl::HIRATE);
  State state = editor->getState(initialState);
  osl::vector<osl::record::opening::WMove> moves = state.getMoves();
  hist = new MoveHist(this);
  list = new MoveListView(moves, this);
  sstate = state.getState();
  board = new Board(sstate, this);
  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(hist);
  mainLayout->addWidget(board);
  mainLayout->addWidget(list);
  connect(list, SIGNAL(selected(osl::Move)),
	  SLOT(update(osl::Move)));
  connect(list, SIGNAL(selected(osl::Move)),
	  board, SLOT(move(osl::Move)));
  connect(list, SIGNAL(selected(osl::Move)),
	  hist, SLOT(add(osl::Move)));
  connect(hist, SIGNAL(selected(osl::SimpleState)),
	  this, SLOT(setState(osl::SimpleState)));
  connect(hist, SIGNAL(selected(osl::SimpleState)),
	  board, SLOT(setState(osl::SimpleState)));
  connect(board, SIGNAL(moved(osl::Move)),
	  hist, SLOT(add(osl::Move)));
  connect(board, SIGNAL(moved(osl::Move)),
	  this, SLOT(update(osl::Move)));
}

OpeningEditor::~OpeningEditor()
{
  delete editor;
}

void OpeningEditor::update(osl::Move m)
{
  osl::ApplyMoveOfTurn::doMove(sstate, m);
  State state = editor->getState(sstate);
  osl::vector<osl::record::opening::WMove> moves = state.getMoves();
  list->update(moves);
}

void OpeningEditor::setState(osl::SimpleState s)
{
  if (! (sstate == s))
  {
    sstate = s;
    State state = editor->getState(sstate);
    osl::vector<osl::record::opening::WMove> moves = state.getMoves();
    list->update(moves);
  }
}

void OpeningEditor::back()
{
  hist->back();
}
