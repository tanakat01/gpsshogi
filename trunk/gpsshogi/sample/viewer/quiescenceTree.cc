#include "quiescenceTree.h"

#include "osl/search/simpleHashRecord.h"
#include "osl/search/simpleHashTable.h"

#include "gpsshogi/gui/util.h"

#include <qaction.h>
#include <qmessagebox.h>
#include <qpopupmenu.h>
#include <sstream>

class QuiescenceItem : public MoveTreeItem
{
public:
  QuiescenceItem(MoveTree *parent, osl::Move m,
		 bool bestMove,
		 const osl::search::SimpleHashRecord *record)
    : MoveTreeItem(parent, m),
      bestMove(bestMove), record(record) {
    setUpText(m, record);
  }
  QuiescenceItem(QuiescenceItem *parent, osl::Move m,
		 bool bestMove,
		 const osl::search::SimpleHashRecord *record)
    : MoveTreeItem(parent, m),
      bestMove(bestMove), record(record) {
    setUpText(m, record);
  }
  void paintCell(QPainter *p, const QColorGroup &cg,
		 int column, int width, int align);
  bool isBestMove() const {
    return bestMove;
  }
  const osl::search::SimpleHashRecord *getRecord() const {
    return record;
  }
private:
  void setUpText(osl::Move, const osl::search::SimpleHashRecord *record);
  const char *staticValueType();
  QString staticValue();

  bool bestMove;
  const osl::search::SimpleHashRecord *record;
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

void QuiescenceItem::setUpText(osl::Move move,
			       const osl::search::SimpleHashRecord *record)
{
  int column = 0;
  setText(column++, (move.isInvalid() ? "ROOT"
		     : gpsshogi::gui::Util::moveToString(move)));
  if (!record)
    return;
  setText(column++, record->qrecord.lowerDepth() >= 0 ?
	  QString("%1").arg(record->qrecord.lowerBound()) : "*");
  setText(column++, record->qrecord.upperDepth() >= 0 ?
	  QString("%1").arg(record->qrecord.upperBound()) : "*");
  setText(column++, QString("%1").arg(record->qrecord.lowerDepth()));
  setText(column++, QString("%1").arg(record->qrecord.upperDepth()));
  setText(column++, staticValueType());
  setText(column++, staticValue());
}

const char *QuiescenceItem::
staticValueType()
{
  if (! record)
    return "*";
  return osl::search::QuiescenceRecord::
    toString(record->qrecord.staticValueType());
}

QString QuiescenceItem::
staticValue()
{
  if (! record)
    return "*";
  return (record->qrecord.hasStaticValue()
	  ? QString("%1").arg(record->qrecord.staticValue()) 
	  : "*");
}


QuiescenceTree::QuiescenceTree(QWidget *parent, const char *name)
  : MoveTree(parent, name)
{
  addColumn("Move");
  addColumn("Lower Bound");
  addColumn("Upper Bound");
  addColumn("Lower Limit");
  addColumn("Upper Limit");
  addColumn("Static Value Type");
  addColumn("Static Value");

  for (int i = 1; i < columns(); i++)
  {
    setColumnAlignment(i, Qt::AlignRight);
  }
}

void QuiescenceTree::showRecord(const osl::hash::HashKey& key, 
				const osl::search::SimpleHashTable *table)
{
  clear();
  const osl::search::SimpleHashRecord *record = table->find(key);
  addItem(0, key, table, record);
  // Root
  if (record)
  {
    new QuiescenceItem(this,
		       osl::Move::INVALID(),
		       false,
		       record);
  }
}

void QuiescenceTree::addItem(QuiescenceItem *parent,
			     const osl::hash::HashKey& key,
			     const osl::search::SimpleHashTable *table,
			     const osl::search::SimpleHashRecord *record)
{
  if (!record)
    return;

  const osl::search::QuiescenceRecord& qrecord = record->qrecord;
  for (size_t i = 0; i < qrecord.moves().size(); i++)
  {
    QuiescenceItem *item;
    const osl::Move move = qrecord.moves()[i];
    const osl::hash::HashKey newKey = key.newHashWithMove(move);
    const osl::search::SimpleHashRecord *newRecord = table->find(newKey);
    if (parent)
      item = new QuiescenceItem(parent, move,
				qrecord.bestMove() == move,
				newRecord);
    else
      item = new QuiescenceItem(this, move,
				qrecord.bestMove() == move,
				newRecord);
    addItem(item, newKey, table, newRecord);
  }
}

void QuiescenceTree::showContextMenu(QPopupMenu * contextMenu)
{
  contextMenu->insertSeparator();
  QAction *showRecordAction = new QAction("Dump Record Data", 0,
					   contextMenu);
  showRecordAction->addTo(contextMenu);
  connect(showRecordAction, SIGNAL(activated()),
	  this, SLOT(showRecord()));
}

void QuiescenceTree::showRecord()
{
  QuiescenceItem *item = (QuiescenceItem *) selectedItem();
  if (!item || !item->getRecord())
    return;

  std::ostringstream oss(std::ostringstream::out);
  const osl::search::QuiescenceRecord& record = item->getRecord()->qrecord;
  record.dump(oss);
  QMessageBox::information(this, "QuiescenceRecord Dump",
			   QString(oss.str()), QMessageBox::Ok);
}
