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

class MoveItem : public QListViewItem
{
public:
  MoveItem(QListView *parent,
	   QString str1, QString str2, QString str3, QString str4)
    : QListViewItem(parent, str1, str2, str3, str4) {
  }
  int compare(QListViewItem *i, int col, bool ascending) const;
};

int MoveItem::compare(QListViewItem *i, int col, bool ascending) const
{
  if (col == 0)
  {
    bool dummy;
    int x = key(col, ascending).toInt(&dummy);
    int y = i->key(col, ascending).toInt(&dummy);
    if (x < y)
      return -1;
    else if (x == y)
      return 0;
    else
      return 1;
  }
  else
    return key(col, ascending).compare(i->key(col, ascending));
}

MoveGeneratorDialog::MoveGeneratorDialog(const osl::state::SimpleState &state,
					 const osl::stl::vector<osl::Move> &moves,
					 int limit,
					 QWidget *parent, const char *name)
  : QDialog(parent, name)
{
  QListView *list = new QListView(this);
  list->addColumn("");
  list->addColumn("Category");
  list->addColumn("Move");
  list->addColumn("Porbability");
  list->setSorting(list->columns() + 1);
  list->setColumnAlignment(1, Qt::AlignRight);
  list->setColumnAlignment(3, Qt::AlignRight);

  osl::container::MoveStack history;
  osl::state::NumEffectState newState(state);
  osl::category::CategoryEnv env(&newState, limit, &history);

  for (size_t i = 0; i < moves.size(); i++)
  {
    osl::ApplyMoveOfTurn::doMove(newState, moves[i]);
    history.push(moves[i]);
  }
  osl::category::analyzer::CategoryMoveVector categoryMoves;
  categoryMoves.generateAndSet<osl::category::StandardMoveGenerator>(env);
  int count = 0;
  for (osl::category::analyzer::CategoryMoveVector::const_iterator p = categoryMoves.begin();
       p != categoryMoves.end(); p++)
    {
      for (osl::container::MoveLogProbVector::const_iterator q = p->moves.begin();
	   q != p->moves.end(); q++)
	{
	  new MoveItem(list, QString("%1").arg(count), p->category,
		       gpsshogi::gui::Util::moveToString(q->getMove()),
		       QString("%1").arg(q->getLogProb()));
	}
      count++;
    }

  QVBoxLayout *layout = new QVBoxLayout(this);
  layout->addWidget(list);
  QPushButton *button = new QPushButton(this);
  button->setText("&OK");
  layout->addWidget(button);
  connect(button, SIGNAL(clicked()), this, SLOT(accept()));
  resize(layout->sizeHint());
}
