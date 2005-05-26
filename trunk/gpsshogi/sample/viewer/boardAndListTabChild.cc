#include "boardAndListTabChild.h"
#include "moveTree.h"

#include "osl/stl/vector.h"
#include "osl/apply_move/applyMove.h"

#include "gpsshogi/gui/board.h"
#include "moveGeneratorDialog.h"
#include <qinputdialog.h>

BoardAndListTabChild::BoardAndListTabChild(QWidget *parent, const char *name)
  : BoardTabChild(parent, name), numMoves(0), moveGenerateLimit(1000)
{
}

void BoardAndListTabChild::init()
{
  board->setManualMovement(false);
  moveTree->setRootIsDecorated(true);
  connect(moveTree, SIGNAL(clicked(QListViewItem *, const QPoint&, int)),
	  this, SLOT(updateBoardSlot(QListViewItem *)));
  connect(moveTree, SIGNAL(returnPressed(QListViewItem *)),
	  this, SLOT(updateBoardSlot(QListViewItem *)));
  connect(moveTree, SIGNAL(moveGenerate()),
	  this, SLOT(moveGenerateDialog()));
}

void BoardAndListTabChild::updateBoardSlot(QListViewItem *item)
{
  if (item)
    updateBoard(item);
}

void BoardAndListTabChild::updateBoard(QListViewItem *li)
{
  MoveTreeItem *item = (MoveTreeItem *)li;
  osl::stl::vector<osl::Move> moves;
  for (; item; item = (MoveTreeItem *)item->parent())
  {
    moves.push_back(item->getMove());
  }
  osl::state::SimpleState newState(initialState);
  for (int i = moves.size() - 1; i >= 0; i--)
  {
    if (moves[i].isInvalid())
      break;
    osl::ApplyMoveOfTurn::doMove(newState, moves[i]);
  }
  numMoves = moves.size();
  board->setState(newState); 
}

void BoardAndListTabChild::forward()
{
  tryForward();
  return;
}

bool BoardAndListTabChild::tryForward()
{
  MoveTreeItem *item = (MoveTreeItem *)moveTree->selectedItem();
  if (item)
  {
    item->setOpen(true);
  }
  for (MoveTreeItem *child =
	 (MoveTreeItem *)(item ? item->firstChild() : moveTree->firstChild());
       child;
       child = (MoveTreeItem *)child->nextSibling())
  {
    if (child->isBestMove())
    {
      updateBoard(child);
      moveTree->setSelected(child, true);
      moveTree->ensureItemVisible(child);
      return true;
    }
  }
  return false;
}

void BoardAndListTabChild::backward()
{
  MoveTreeItem *item = (MoveTreeItem *)moveTree->selectedItem();
  if (item && item->parent())
  {
    updateBoard((MoveTreeItem *)item->parent());
    moveTree->setSelected(item->parent(), true);
    moveTree->ensureItemVisible(item->parent());
  }
  else
  {
    updateBoard(0);
    if (item)
    {
      moveTree->setSelected(item, false);
      moveTree->ensureItemVisible(item);
    }
  }
}

osl::state::SimpleState BoardAndListTabChild::getStateAndMovesToCurrent(osl::stl::vector<osl::Move> &moves)
{
  MoveTreeItem *item = (MoveTreeItem *)moveTree->selectedItem();
  osl::stl::vector<osl::Move> movesOnTree;
  for (; item; item = (MoveTreeItem *)item->parent())
  {
    movesOnTree.push_back(item->getMove());
  }
  for (int i = movesOnTree.size() - 1; i >= 0; i--)
  {
    moves.push_back(movesOnTree[i]);
  }
  return initialState;
}

void BoardAndListTabChild::toLastState()
{
  while (tryForward())
    ;
}

QWidget *BoardAndListTabChild::moveGenerateDialog()
{
  bool ok;

  int value = QInputDialog::getInteger("View Generated Moves",
				       "Generator Limit",
				       moveGenerateLimit,
				       0, 2147483647, 1, &ok, this);
  if (ok)
  {
    osl::stl::vector<osl::Move> moves;
    osl::state::SimpleState state = getStateAndMovesToCurrent(moves);
    MoveGeneratorDialog *dialog = new MoveGeneratorDialog(state, moves,
							  value, this);
    dialog->show();
    dialog->raise();
    return dialog;
  }

  return 0;
}
