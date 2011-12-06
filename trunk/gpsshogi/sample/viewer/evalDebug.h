#ifndef _EVAL_DEBUG_H
#define _EVAL_DEBUG_H

#include <QWidget>
#include <QDialog>
#include <QModelIndex>
#include "osl/state/numEffectState.h"
#include "osl/stl/vector.h"
#include "osl/container/pieceValues.h"

class OpenMidEndingEvalDebugModel;
class OpenMidEndingEvalDebug : public QWidget
{
  Q_OBJECT
public:
  OpenMidEndingEvalDebug(
    const osl::state::NumEffectState &s,
    QWidget *parent = 0, const char *name = 0);
  void setStatus(const osl::state::SimpleState &state);
private:
  OpenMidEndingEvalDebugModel *model;
};

class OpenMidEndingEvalDebugDialog : public QDialog
{
  Q_OBJECT
public:
  OpenMidEndingEvalDebugDialog(const osl::state::SimpleState &s,
		      QWidget *parent = 0, const char *name = 0);
public slots:
  void setStatus(const osl::state::SimpleState &state,
		 const osl::stl::vector<osl::Move> &,
		 int, osl::Move);
private:
  OpenMidEndingEvalDebug *debug;
};

#endif // _EVAL_DEBUG_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
