#ifndef _MOVELIST_H
#define _MOVELIST_H
#include <qlistview.h>
#include <osl/stl/vector.h>
#include <osl/record/opening/openingBook.h>

class MoveListView : public QListView
{
Q_OBJECT
public:
  MoveListView(osl::vector<osl::record::opening::WMove>& moves,
	       QWidget *parent = 0, const char *name = 0, WFlags f = 0);
  void update(osl::vector<osl::record::opening::WMove> moves);
signals:
  void selected(osl::Move m);
private slots:
  void update(QListViewItem *item);
};

#endif // _MOVELIST_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
