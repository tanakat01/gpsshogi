#include "quiescenceTree.h"

#include "osl/search/simpleHashRecord.h"
#include "osl/search/simpleHashTable.h"

#include "gpsshogi/gui/util.h"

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
}

void QuiescenceTree::showRecord(const osl::hash::HashKey& key, 
				const osl::search::SimpleHashTable *table)
{
  const osl::search::SimpleHashRecord *record = table->find(key);
  addItem(0, key, table, record);
  // Root
  if (record)
  {
    new QuiescenceItem(this,
		       osl::Move::PASS(),
		       false,
		       "ROOT",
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

void QuiescenceTree::addItem(QuiescenceItem *parent,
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
      item = new QuiescenceItem(this, move,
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
