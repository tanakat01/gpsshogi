#ifndef _EVAL_DEBUG_H
#define _EVAL_DEBUG_H

#include <QWidget>
#include <QDialog>
#include <QModelIndex>
#include "osl/state/numEffectState.h"
#include "osl/stl/vector.h"

class QAbstractItemModel;
class EvalDebugDetail;
class EvalDebugModel;

class EvalDebug : public QWidget
{
  Q_OBJECT
public:
  EvalDebug(
    const osl::state::NumEffectState &s,
    QWidget *parent = 0, const char *name = 0);
  void setStatus(const osl::state::SimpleState &state);
private slots:
  void itemClicked(const QModelIndex &index);
private:
  EvalDebugModel *model;
  EvalDebugDetail *detail;
};

class EvalDebugDialog : public QDialog
{
  Q_OBJECT
public:
  EvalDebugDialog(const osl::state::SimpleState &s,
		  QWidget *parent = 0, const char *name = 0);
public slots:
  void setStatus(const osl::state::SimpleState &state,
		 const osl::stl::vector<osl::Move> &,
		 int, osl::Move);
private:
  EvalDebug *debug;
};

#endif // _EVAL_DEBUG_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
