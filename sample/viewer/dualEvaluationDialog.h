/* dualEvaluationDialog.h
 */
#ifndef _DUALEVALUATIONDIALOG_H
#define _DUALEVALUATIONDIALOG_H

#include "osl/record/searchInfo.h"
#include "osl/stl/vector.h"
#include <qdialog.h>

class DualEvaluationGraph;
class DualEvaluationDialog : public QDialog
{
Q_OBJECT
public:
  DualEvaluationDialog(QWidget *parent = 0, const char *name = 0);
  void setInfo(const osl::stl::vector<osl::record::SearchInfo>& info);
  void emitSelected(int index) { // XXX
    emit selected(index);
  }
  void showEvent(QShowEvent *);
  void hideEvent(QHideEvent *);
public slots:
  void setIndex(int index);
signals:
  void selected(int index);
private:
  DualEvaluationGraph *graph;
  static QRect lastGeometry;
};


#endif /* _DUALEVALUATIONDIALOG_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
