#include "osl/applyMove.h"
#include "moveHist.h"
#include "util.h"

class MoveHistItem : public QListBoxText
{
public:
  MoveHistItem(osl::Move m);
  osl::Move getMove() const {
    return move;
  }
private:
  osl::Move move;
};

MoveHistItem::MoveHistItem(osl::Move m)
  : QListBoxText(Util::moveToString(m)), move(m)
{
}

MoveHist::MoveHist(QWidget *parent, const char *name, WFlags f)
  : QListBox(parent, name, f)
{
  connect(this, SIGNAL(selected(int)), SLOT(update(int)));
}

void MoveHist::add(osl::Move m)
{
  if (!redo.empty())
  {
    if (m == redo.back())
      redo.pop_back();
    else
      redo.clear();
  }
  insertItem(new MoveHistItem(m));
}

void MoveHist::update(int index)
{
  redo.clear();
  // count() reduces in each loop.
  // This has to be done in this order to record redo stack correctly.
  for (unsigned int i = index + 1; i < count();)
  {
    redo.push_back(((MoveHistItem *)item(index + 1))->getMove());
    removeItem(i);
  }
  updateToEnd();
}

void MoveHist::updateToEnd()
{
  osl::SimpleState state(osl::HIRATE);
  for (unsigned int i = 0; i < count() ; i++)
  {
    MoveHistItem *histItem = (MoveHistItem *) item(i);
    osl::ApplyMoveOfTurn::doMove(state, histItem->getMove());
  }
  emit selected(state);
}

void MoveHist::back()
{
  if (count() > 0)
  {
    redo.push_back(((MoveHistItem *)item(count() - 1))->getMove());
    removeItem(count() - 1);
    updateToEnd();
  }
}

void MoveHist::forward()
{
  if (redo.empty())
    return;
  insertItem(new MoveHistItem(redo.back()));
  redo.pop_back();
  updateToEnd();
}
