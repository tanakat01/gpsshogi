#include "quiescenceViewer.h"
#include "moveTree.h"
#include "quiescencesearchdialog.h"

#include "gpsshogi/gui/board.h"
#include "gpsshogi/gui/util.h"

#include "osl/eval/pieceEval.h"
#include "osl/eval/compositEval.h"
#include "osl/eval/ppair/piecePairEval.h"
#include "osl/search/quiescenceSearch.h"
#include "osl/search/quiescenceSearch.tcc"
#include "osl/apply_move/applyMove.h"

#include <qcombobox.h>
#include <qlayout.h>

class QuiescenceItem : public MoveTreeItem
{
public:
  QuiescenceItem(MoveTree *parent, osl::Move m,
		 bool bestMove,
		 QString str1 = QString::null, QString str2 = QString::null,
		 QString str3 = QString::null, QString str4 = QString::null,
		 QString str5 = QString::null, QString str6 = QString::null,
		 QString str7 = QString::null, QString str8 = QString::null)
    : MoveTreeItem(parent, m, str1, str2, str3, str4, str5, str6, str7, str8),
      bestMove(bestMove) {
  }
  QuiescenceItem(QuiescenceItem *parent, osl::Move m,
		 bool bestMove,
		 QString str1 = QString::null, QString str2 = QString::null,
		 QString str3 = QString::null, QString str4 = QString::null,
		 QString str5 = QString::null, QString str6 = QString::null,
		 QString str7 = QString::null, QString str8 = QString::null)
    : MoveTreeItem(parent, m, str1, str2, str3, str4, str5, str6, str7, str8),
      bestMove(bestMove) {
  }
  void paintCell(QPainter *p, const QColorGroup &cg,
		 int column, int width, int align);
  bool isBestMove() const {
    return bestMove;
  }
private:
  bool bestMove;
};

void QuiescenceItem::paintCell(QPainter *p, const QColorGroup &cg,
			       int column, int width, int align)
{
  if (column == 0)
  {
    QColorGroup colorGroup(cg);
    QColor bestColor(colorGroup.text());
    if (bestMove)
    {
      bestColor =  QColor("blue");
    }
    colorGroup.setColor(QColorGroup::Text, bestColor);
    MoveTreeItem::paintCell(p, colorGroup, column, width, align);
  }
  else
    MoveTreeItem::paintCell(p, cg, column, width, align);
}

QuiescenceViewer::QuiescenceViewer(QWidget *parent, const char *name)
  : BoardAndListTabChild(parent, name)
{
  moveTree = new MoveTree(this);
  moveTree->addColumn("Move");
  moveTree->addColumn("Lower Bound");
  moveTree->addColumn("Upper Bound");
  moveTree->addColumn("Lower Limit");
  moveTree->addColumn("Upper Limit");
  moveTree->addColumn("Static Value Type");
  moveTree->addColumn("Static Value");

  rootView = new QListView(this);
  rootView->addColumn("Lower Bound");
  rootView->addColumn("Upper Bound");
  rootView->addColumn("Lower Limit");
  rootView->addColumn("Upper Limit");
  rootView->addColumn("Static Value Type");
  rootView->addColumn("Static Value");
  QVBoxLayout *eastLayout = new QVBoxLayout;
  eastLayout->addWidget(moveTree);
  eastLayout->addWidget(rootView);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);
  mainLayout->addLayout(eastLayout);
  moveTree->setRootIsDecorated(true);

  connect(moveTree, SIGNAL(clicked(QListViewItem *, const QPoint&, int)),
	  this, SLOT(updateBoardSlot(QListViewItem *)));
  connect(moveTree, SIGNAL(returnPressed(QListViewItem *)),
	  this, SLOT(updateBoardSlot(QListViewItem *)));
  board->setManualMovement(false);
}

bool QuiescenceViewer::analyze(const osl::state::SimpleState& s,
			       const osl::stl::vector<osl::Move>& moves)
{
  boost::scoped_ptr<QuiescenceSearchDialog> dialog(new QuiescenceSearchDialog(this));
  int result = dialog->exec();
  if (result != QDialog::Accepted)
    return false;
  moveTree->clear();
  rootView->clear();
  initialState = s;
  for (size_t i = 0; i < moves.size(); i++)
  {
    osl::ApplyMoveOfTurn::doMove(initialState, moves[i]);
  }
  board->setState(initialState);
  const osl::Move last_move = (moves.size() > 0) ? moves[moves.size() - 1] : osl::Move::PASS();
 
  if (dialog->algorithmComboBox->currentText() == "Composite Eval")
  {
    analyze<osl::eval::CompositEval>(initialState, last_move);
  }
  else if (dialog->algorithmComboBox->currentText() == "Piece Eval")
  {
    analyze<osl::eval::PieceEval>(initialState, last_move);
  }
  else if (dialog->algorithmComboBox->currentText() == "Piece Pair Eval")
  {
    analyze<osl::eval::PieceEval>(initialState, last_move);
  }
  else
    abort(); // shouldn't happen
  return true;
}

template <class Eval>
void QuiescenceViewer::analyze(const osl::state::SimpleState& s,
			       const osl::Move last_move)
{
  typedef osl::search::QuiescenceSearch<osl::state::HashEffectState,Eval> qsearch_t;

  osl::state::HashEffectState state(s);
  osl::search::SimpleHashTable table(100000, -4, false);
  qsearch_t qs(state, table);

  Eval ev(state);
  qs.search(state.getTurn(), ev, last_move);

  const osl::hash::HashKey& key = state.getHash();
  const osl::search::SimpleHashRecord *record = table.find(key);
  addItem(0, key, &table, record);

  // Root
  if (record)
  {
    new QListViewItem(rootView,
		      record->qrecord.lower_depth >= 0 ?
		      QString("%1").arg(record->qrecord.lower_bound) :
		      "*",
		      record->qrecord.upper_depth >= 0 ?
		      QString("%1").arg(record->qrecord.upper_bound) :
		      "*",
		      QString("%1").arg(record->qrecord.lower_depth),
		      QString("%1").arg(record->qrecord.upper_depth),
		      QString("%1").arg(record->qrecord.static_value_type),
		      QString("%1").arg(record->qrecord.static_value));
  }
}

void QuiescenceViewer::addItem(QuiescenceItem *parent,
			       const osl::hash::HashKey& key,
			       const osl::search::SimpleHashTable *table,
			       const osl::search::SimpleHashRecord *record)
{
  if (!record)
    return;

  const osl::search::QuiescenceRecord& qrecord = record->qrecord;
  for (size_t i = 0; i < qrecord.moves.size(); i++)
  {
    QuiescenceItem *item;
    const osl::Move move = qrecord.moves[i];
    const osl::hash::HashKey newKey = key.newHashWithMove(move);
    const osl::search::SimpleHashRecord *newRecord = table->find(newKey);
    if (parent)
      item = new QuiescenceItem(parent, move,
				qrecord.bestMove == move,
				gpsshogi::gui::Util::moveToString(move),
				(newRecord && newRecord->qrecord.lower_depth >= 0) ?
				QString("%1").arg(newRecord->qrecord.lower_bound) :
				"*",
				(newRecord && qrecord.upper_depth >= 0) ?
				QString("%1").arg(newRecord->qrecord.upper_bound) :
				"*",
				newRecord ? QString("%1").arg(newRecord->qrecord.lower_depth) : "*",
				newRecord ? QString("%1").arg(newRecord->qrecord.upper_depth) : "*",
				newRecord ? QString("%1").arg(newRecord->qrecord.static_value_type) : "*",
				newRecord ? QString("%1").arg(newRecord->qrecord.static_value) : "*");
    else
      item = new QuiescenceItem(moveTree, move,
				qrecord.bestMove == move,
				gpsshogi::gui::Util::moveToString(move),
				(newRecord && newRecord->qrecord.lower_depth >= 0) ?
				QString("%1").arg(newRecord->qrecord.lower_bound) :
				"*",
				(newRecord && qrecord.upper_depth >= 0) ?
				QString("%1").arg(newRecord->qrecord.upper_bound) :
				"*",
				newRecord ? QString("%1").arg(newRecord->qrecord.lower_depth) : "*",
				newRecord ? QString("%1").arg(newRecord->qrecord.upper_depth) : "*",
				newRecord ? QString("%1").arg(newRecord->qrecord.static_value_type) : "*",
				newRecord ? QString("%1").arg(newRecord->qrecord.static_value) : "*");
    addItem(item, newKey, table, newRecord);
  }
}
