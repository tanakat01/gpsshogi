#ifndef _MOVELIST_H
#define _MOVELIST_H
#include <qlistview.h>
#include <qpoint.h>
#include <osl/stl/vector.h>
#include <osl/record/opening/openingBook.h>

class MoveItem : public QListViewItem
{
public:
  MoveItem(osl::Move m, int weight, QListView *parent);
  osl::Move getMove() const {
    return move;
  }
  int getWeight() const {
    return weight;
  }
  void setWeight(int newWeight) {
    weight = newWeight;
  }
  int compare(QListViewItem *i, int col, bool ascending) const;
private:
  QString moveToString(osl::Move m);
  osl::Move move;
  int weight;
};

class MoveListView : public QListView
{
Q_OBJECT
public:
  MoveListView(osl::vector<osl::record::opening::WMove>& moves,
	       QWidget *parent = 0, const char *name = 0, WFlags f = 0);
  void update(osl::vector<osl::record::opening::WMove> moves);
signals:
  void selected(osl::Move m, int weight);
  void updated(MoveItem *item);
private slots:
  void update(QListViewItem *item);
  void renamed(QListViewItem *item, int column, const QString& text);
  void startEdit(QListViewItem *item, const QPoint& p, int c);
};

#endif // _MOVELIST_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
