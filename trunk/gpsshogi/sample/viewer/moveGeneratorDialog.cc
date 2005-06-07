#include "moveGeneratorDialog.h"
#include "osl/category/categoryEnv.h"
#include "osl/category/analyzer/categoryMoveVector.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/apply_move/applyMove.h"
#include "osl/container/moveStack.h"
#include "gpsshogi/gui/util.h"

#include <qlayout.h>
#include <qpushbutton.h>
#include <qlistview.h>
#include <qspinbox.h>

class MoveItem : public QListViewItem
{
public:
  MoveItem(QListView *parent, osl::Move move,
	   bool selected,
	   QString str1, QString str2, QString str3, QString str4)
    : QListViewItem(parent, str1, str2, str3, str4), move(move),
      selected(selected) {
  }
  int compare(QListViewItem *i, int col, bool ascending) const;
  osl::Move getMove() const {
    return move;
  }
  void paintCell(QPainter *p, const QColorGroup &cg,
		 int column, int width, int align);
private:
  osl::Move move;
  bool selected;
};

int MoveItem::compare(QListViewItem *i, int col, bool ascending) const
{
  if (col == 0 || col == 3)
  {
    bool dummy;
    int x = key(col, ascending).toInt(&dummy);
    int y = i->key(col, ascending).toInt(&dummy);
    if (x < y)
      return -1;
    else if (x == y)
    {
      if (col == 0)
	return compare(i, 3, ascending);
      else
	return 0;
    }
    else
      return 1;
  }
  else if (col == 2)
  {
    MoveItem *item = (MoveItem *)i;
    return gpsshogi::gui::Util::compare(getMove(), item->getMove());
  }
  else
    return key(col, ascending).compare(i->key(col, ascending));
}

void MoveItem::paintCell(QPainter *p, const QColorGroup &cg,
			 int column, int width, int align)
{
  if (selected)
  {
    QColorGroup colorGroup(cg);
    colorGroup.setColor(QColorGroup::Text, QColor("blue"));
    QListViewItem::paintCell(p, colorGroup, column, width, align);
  }
  else
    QListViewItem::paintCell(p, cg, column, width, align);
}

MoveGeneratorDialog::MoveGeneratorDialog(const osl::state::SimpleState &state,
					 const osl::stl::vector<osl::Move> &moves,
					 int limit, osl::Move next,
					 QWidget *parent, const char *name)
  : QDialog(parent, name), limit(limit), state(state), moves(moves),
    next_move(next)
{
  list = new QListView(this);
  list->addColumn("");
  list->addColumn("Category");
  list->addColumn("Move");
  list->addColumn("Probability");
  list->setColumnAlignment(0, Qt::AlignRight);
  list->setColumnAlignment(3, Qt::AlignRight);

  QVBoxLayout *layout = new QVBoxLayout(this);
  spinBox = new QSpinBox(this);
  spinBox->setRange(0, 2000);
  spinBox->setSteps(100, 200);
  layout->addWidget(spinBox);
  layout->addWidget(list);
  QPushButton *button = new QPushButton(this);
  button->setText("&OK");
  layout->addWidget(button);
  connect(spinBox, SIGNAL(valueChanged(int)), SLOT(setLimit(int)));
  connect(button, SIGNAL(clicked()), this, SLOT(accept()));

  updateMoves();

  resize(layout->sizeHint());
}

void MoveGeneratorDialog::updateMoves()
{
  list->clear();
  spinBox->setValue(limit);
  osl::container::MoveStack history;
  osl::state::NumEffectState newState(state);
  osl::category::CategoryEnv env(&newState, limit, &history);

  for (size_t i = 0; i < moves.size(); i++)
  {
    osl::ApplyMoveOfTurn::doMove(newState, moves[i]);
    history.push(moves[i]);
  }
  osl::category::analyzer::CategoryMoveVector categoryMoves;
  categoryMoves.generateAndSetDetailed<osl::category::StandardMoveGenerator>(env);
  int count = 0;
  for (osl::category::analyzer::CategoryMoveVector::const_iterator p = categoryMoves.begin();
       p != categoryMoves.end(); p++)
  {
    for (osl::container::MoveLogProbVector::const_iterator q = p->moves.begin();
	 q != p->moves.end(); q++)
    {
      new MoveItem(list, q->getMove(),
		   q->getMove() == next_move,
		   QString("%1").arg(count), p->category.c_str(),
		   gpsshogi::gui::Util::moveToString(q->getMove()),
		   QString("%1").arg(q->getLogProb()));
    }
    count++;
  }

}

void MoveGeneratorDialog::setLimit(int new_limit)
{
  limit = new_limit;
  updateMoves();
}

#include <iostream>
void MoveGeneratorDialog::setStatus(const osl::state::SimpleState &s,
				    const osl::stl::vector<osl::Move> &m,
				    int l, osl::Move next)
{
  state = s;
  moves = m;
  limit = l;
  next_move = next;
  updateMoves();
}
