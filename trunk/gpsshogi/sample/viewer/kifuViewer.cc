#include "kifuViewer.h"
#include "moveList.h"

#include "gpsshogi/gui/board.h"

#include "osl/record/csaRecord.h"
#include "osl/record/kisen.h"
#include "osl/apply_move/applyMove.h"

#include <qlayout.h>
#include <qlistbox.h>

KifuViewer::KifuViewer(QWidget *parent, const char *name)
  : BoardTabChild(parent, name),
    index(-1)
{
  list = new MoveList(this);
  players = new QListBox(this);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(list);
  mainLayout->addWidget(board);
  mainLayout->addWidget(players);

  connect(list, SIGNAL(selected(int)),
	  this, SLOT(updateIndex(int)));
  connect(board, SIGNAL(moved(osl::Move)),
	  this, SLOT(boardMoved(osl::Move)));
}

void KifuViewer::forward()
{
  if (index >= (int) list->numMoves() - 1)
    return;

  if (moves.size() > 0)
  {
    updateStateToIndex(index);
  }

  osl::Move move = list->getMove(++index);

  if (!move.isPass())
  {
    list->setSelected(index, true);
    list->ensureCurrentVisible();
    board->move(move);
  }
  moves.clear(); // beware of the order.  boardMoved is called from
		 // above board->move.
}

void KifuViewer::backward()
{
  if (index < 0)
  {
    if (moves.size() > 0)
    {
      updateStateToIndex(index);
      moves.clear();
    }

    return;
  }

  updateStateToIndex(--index);
  list->setSelected(index, true);
  list->ensureCurrentVisible();
  moves.clear();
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
  else
  {
    moves.push_back(move);
  }
}

void KifuViewer::open(const std::string& filename)
{
  players->clear();
  osl::record::csa::CsaFile csaFile(filename);

  initialState = csaFile.getInitialState();
  const osl::record::Record &record = csaFile.getRecord();
  osl::stl::vector<osl::Move> moves;
  osl::stl::vector<int> time;
  record.getMoves(moves, time);
  board->setState(initialState);
  list->setState(initialState, moves, time);
  players->insertItem(new QListBoxText(QString::fromUtf8("先手: ") +
				       record.getPlayer(osl::BLACK)));
  players->insertItem(new QListBoxText(QString::fromUtf8("後手: ") +
				       record.getPlayer(osl::WHITE)));
  index = -1;
}


void KifuViewer::open(const std::string& filename, int index)
{
  players->clear();
  osl::record::KisenFile kisenFile(filename);

  initialState = kisenFile.getInitialState();
  osl::stl::vector<osl::Move> moves = kisenFile.getMoves(index);
  osl::stl::vector<int> t(moves.size(), 1);
  board->setState(initialState);
  list->setState(initialState, moves, t);
  index = -1;
}

osl::state::SimpleState KifuViewer::getStateAndMovesToCurrent(osl::stl::vector<osl::Move> &m)
{
  for (int i = 0; i <= index; i++)
  {
    m.push_back(list->getMove(i));
  }
  for (int i = 0; i < (int)moves.size(); i++)
  {
    m.push_back(moves[i]);
  }
  return initialState;
}

void KifuViewer::toInitialState()
{
  moves.clear();
  index = -1;
  BoardTabChild::toInitialState();
}

void KifuViewer::updateIndex(int i)
{
  moves.clear();
  index = i;
  updateStateToIndex(i);
}
