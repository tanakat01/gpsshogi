#include "osl/apply_move/applyMove.h"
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

void MoveHist::initialState()
{
  update(-1);
}

void MoveHist::update(int index)
{
  redo.clear();
  for (int i = count() - 1; i > index; i--)
  {
    redo.push_back(((MoveHistItem *)item(i))->getMove());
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
