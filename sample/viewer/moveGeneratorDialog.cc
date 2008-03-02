#include "moveGeneratorDialog.h"
#include "osl/category/categoryEnv.h"
#include "osl/category/analyzer/categoryMoveVector.h"
#include "osl/category/analyzer/generateCategoryMoves.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/search/moveGenerator.h"
#include "osl/search/searchState2.h"
#include "osl/effect_util/effectUtil.h"
#include "osl/eval/progressEval.h"
#include "osl/apply_move/applyMove.h"
#include "osl/container/moveStack.h"
#include "osl/rating/featureSet.h"
#include "osl/rating/ratingEnv.h"
#include "gpsshogi/gui/util.h"

#if QT_VERSION >= 0x040000
#include <Q3ListView>
#else
#include <qlistview.h>
#define Q3ListViewItem QListViewItem
#endif
#include <qlayout.h>
#include <qpushbutton.h>
#include <qspinbox.h>

class MoveItem : public Q3ListViewItem
{
public:
  MoveItem(Q3ListView *parent, osl::Move move,
	   bool selected,
	   QString str1, QString str2, QString str3, QString str4,
	   QString str5, QString str6)
    : Q3ListViewItem(parent, str1, str2, str3, str4, str5, str6), move(move),
      selected(selected) {
  }
  int compare(Q3ListViewItem *i, int col, bool ascending) const;
  osl::Move getMove() const {
    return move;
  }
  void paintCell(QPainter *p, const QColorGroup &cg,
		 int column, int width, int align);
private:
  osl::Move move;
  bool selected;
};

int MoveItem::compare(Q3ListViewItem *i, int col, bool ascending) const
{
  if (col == 0 || col == 3 || col == 4)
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
    Q3ListViewItem::paintCell(p, colorGroup, column, width, align);
  }
  else
    Q3ListViewItem::paintCell(p, cg, column, width, align);
}

MoveGeneratorDialog::MoveGeneratorDialog(const osl::state::SimpleState &state,
					 const osl::stl::vector<osl::Move> &moves,
					 int limit, bool new_gen, osl::Move next,
					 QWidget *parent, const char *name)
  : QDialog(parent, name), limit(limit), state(state), moves(moves),
    next_move(next), new_generation(new_gen)
{
  list = new Q3ListView(this);
  list->addColumn("");
  list->addColumn("Category");
  list->addColumn("Move");
  list->addColumn("Prob.");
  list->addColumn("");		// order
  if (new_generation)
    list->addColumn("Annotate", 400);
  list->setColumnAlignment(0, Qt::AlignRight);
  list->setColumnAlignment(3, Qt::AlignRight);
  list->setColumnAlignment(4, Qt::AlignRight);

  QVBoxLayout *layout = new QVBoxLayout(this);
  spinBox = new QSpinBox(this);
  spinBox->setRange(0, 2000);
#if QT_VERSION >= 0x040000
  spinBox->setSingleStep(100);
#else
  spinBox->setSteps(100, 200);
#endif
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
  osl::eval::ProgressEval eval(newState);
  osl::search::SimpleHashRecord record;

  for (size_t i = 0; i < moves.size(); i++)
  {
    osl::ApplyMoveOfTurn::doMove(newState, moves[i]);
    history.push(moves[i]);
  }
  osl::category::analyzer::CategoryMoveVector categoryMoves;
  if (! new_generation) {
    osl::category::CategoryEnv env(&newState, limit, &history,
				   eval.progress32(), &record);
    osl::category::analyzer::GenerateCategoryMoves::
      generateAndSetDetailed<osl::category::StandardMoveGenerator>(env,categoryMoves);
  } else {
    osl::search::MoveGenerator generator;
    record.is_king_in_check
	= osl::EffectUtil::isKingInCheck(newState.getTurn(), newState);
    osl::eval::ProgressEval eval(newState);
    generator.init(limit, &record, eval, newState, true, osl::Move(), limit == 0);
    osl::checkmate::DualCheckmateSearcher<> checkmate;
    osl::search::SearchState2 sstate(newState, checkmate);
    sstate.setHistory(history);
    generator.generateAll(newState.getTurn(), sstate, categoryMoves);
  }
  int count = 0, move_count = 0;
  for (osl::category::analyzer::CategoryMoveVector::const_iterator p = categoryMoves.begin();
       p != categoryMoves.end(); p++)
  {
    for (osl::container::MoveLogProbVector::const_iterator q = p->moves.begin();
	 q != p->moves.end(); q++, ++move_count)
    {
      static osl::rating::StandardFeatureSet fs;
      osl::RatingEnv env;
      env.make(newState);
      new MoveItem(list, q->getMove(),
		   q->getMove() == next_move,
		   QString("%1").arg(new_generation ? move_count : count),
		   p->category.c_str(),
		   gpsshogi::gui::Util::moveToString(q->getMove()),
		   QString("%1").arg(q->getLogProb()),
		   QString("%1").arg(move_count),
		   (new_generation
		    ? QString("%1").arg(fs.annotate(newState, env, q->getMove()).c_str())
		    : QString("")));
    }
    count++;
  }

}

void MoveGeneratorDialog::setLimit(int new_limit)
{
  limit = new_limit;
  updateMoves();
}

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
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
