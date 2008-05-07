#include "evalDebug.h"

#include <QAbstractTableModel>
#include <QTableView>
#include <QPushButton>
#include <QVBoxLayout>
#include "osl/state/numEffectState.h"
#include "osl/eval/progressEval.h"

class EvalDebugModel : public QAbstractTableModel
{
public:
  EvalDebugModel(const osl::state::NumEffectState &s,
		 QObject *parent = 0);
  int rowCount(const QModelIndex &parent = QModelIndex()) const;
  int columnCount(const QModelIndex &parent = QModelIndex()) const;
  QVariant data(const QModelIndex &index, int role) const;
  QVariant headerData(int section, Qt::Orientation orientation,
		      int role = Qt::DisplayRole) const;
  void setStatus(const osl::state::SimpleState &state);
private:
  QStringList headers;
  osl::eval::ProgressDebugInfo debug_info;
  osl::state::NumEffectState state;
};

EvalDebugModel::EvalDebugModel(
  const osl::state::NumEffectState &s,
  QObject *parent) : QAbstractTableModel(parent), state(s)
{
  osl::eval::ProgressEval eval(state);
  debug_info = eval.debugInfo();
  headers << "Eval" << "Opening" << "Endgame"
	  << "Progress bonus" << "Progress Independent"
	  << "Progress Dependent" << "Minor Pieces" << "Pin";
  // TODO: unscaled opening and endgame values
}

int EvalDebugModel::rowCount(const QModelIndex &) const
{
  return 1;
}

int EvalDebugModel::columnCount(const QModelIndex &) const
{
  return headers.size();
}

QVariant EvalDebugModel::data(const QModelIndex &index, int role) const
{
  if (!index.isValid() || index.row() > rowCount() ||
      index.column() >  columnCount())
    return QVariant();

  if (role == Qt::DisplayRole)
  {
    switch (index.column())
    {
    case 0:
      return debug_info.eval;
    case 1:
      return debug_info.opening * (16 - debug_info.progress);
    case 2:
      return debug_info.endgame * debug_info.progress;
    case 3:
      return debug_info.progress_bonus;
    case 4:
      return debug_info.progress_independent_bonus;
    case 5:
      return debug_info.progress_dependent_bonus;
    case 6:
      return debug_info.minor_piece_bonus;
    case 7:
      return debug_info.pin_bonus;
    default:
      return QVariant();
    }
  }
  else
  {
    return QVariant();
  }
}

QVariant EvalDebugModel::headerData(int section, Qt::Orientation orientation,
				    int role) const
{
  if (role != Qt::DisplayRole || section > headers.size())
    return QVariant();

  if (orientation == Qt::Horizontal)
    return headers[section];
  else
    return QString("%1").arg(section);
}

void EvalDebugModel::setStatus(const osl::state::SimpleState &state)
{
  osl::state::NumEffectState nstate(state);
  osl::eval::ProgressEval eval(nstate);
  debug_info = eval.debugInfo();
  emit dataChanged(index(0, 0), index(0, headers.size()));
}

EvalDebug::EvalDebug(
  const osl::state::NumEffectState &s,
  QWidget *parent, const char *name)
  : QWidget(parent, name)
{
  model = new EvalDebugModel(s, this);
  QVBoxLayout *layout = new QVBoxLayout(this);
  QTableView *view = new QTableView(this);
  view->setModel(model);
  layout->addWidget(view);
}

void EvalDebug::setStatus(const osl::state::SimpleState &state)
{
  model->setStatus(state);
}

EvalDebugDialog::EvalDebugDialog(
  const osl::state::SimpleState &s,
  QWidget *parent, const char *name)
  : QDialog(parent, name)
{
  QVBoxLayout *layout = new QVBoxLayout(this);
  debug = new EvalDebug(osl::state::NumEffectState(s), this);
  layout->addWidget(debug);

  QPushButton *button = new QPushButton(this);
  button->setText("&OK");
  layout->addWidget(button);
  connect(button, SIGNAL(clicked()), this, SLOT(accept()));
}

void EvalDebugDialog::setStatus(
  const osl::state::SimpleState &state,
  const osl::stl::vector<osl::Move> &,
  int, osl::Move)
{
  debug->setStatus(state);
}
