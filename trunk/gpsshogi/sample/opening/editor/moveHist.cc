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
  insertItem(new QListBoxText(QString::fromUtf8("開始")));
  connect(this, SIGNAL(selected(int)), SLOT(update(int)));
}

osl::Move MoveHist::getMove(int index)
{
  MoveHistItem *histItem = (MoveHistItem *) item(index);
  if (histItem == 0)
    return osl::Move();
  else
    return histItem->getMove();
}

void MoveHist::add(osl::Move m)
{
  insertItem(new MoveHistItem(m));
}

void MoveHist::update(int index)
{
  osl::SimpleState state(osl::HIRATE);
  // skip initial state
  for (int i = 1; i <= index; i++)
  {
    MoveHistItem *histItem = (MoveHistItem *) item(i);
    osl::ApplyMoveOfTurn::doMove(state, histItem->getMove());
  }
  for (int i = count() - 1; i > index; i--)
  {
    removeItem(i);
  }
  emit selected(state);
}

void MoveHist::back()
{
  if (count() > 1)
    update(count() - 2);
}
