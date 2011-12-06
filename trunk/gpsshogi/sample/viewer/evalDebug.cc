#include "evalDebug.h"

#include <QAbstractTableModel>
#include <QTableView>
#include <QTreeView>
#include <QPushButton>
#include <QVBoxLayout>
#include <QTableWidget>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include "osl/state/numEffectState.h"
#include "osl/eval/progressEval.h"
#include "osl/eval/endgame/attackDefense.h"
#include "osl/eval/endgame/kingPieceValues.h"
#include "osl/eval/ml/openMidEndingEval.h"
#include "osl/progress/ml/newProgress.h"

using namespace osl::eval::ml;

class OpenMidEndingEvalDebugModel : public QAbstractTableModel
{
public:
  OpenMidEndingEvalDebugModel(const osl::state::NumEffectState &s,
                              QObject *parent = 0);
  int rowCount(const QModelIndex &parent = QModelIndex()) const;
  int columnCount(const QModelIndex &parent = QModelIndex()) const;
  QVariant data(const QModelIndex &index, int role) const;
  QVariant headerData(int section, Qt::Orientation orientation,
		      int role = Qt::DisplayRole) const;
  void setStatus(const osl::state::SimpleState &state);
  const osl::state::NumEffectState &getState() const { return state; }
private:
  int progressAdjustedValue(int progress_stage,
                            int index) const;
  int progressAdjustedTotal(int index) const;
  QStringList headers;
  QStringList row_headers;
  int progress_value;
  osl::eval::ml::OpenMidEndingEvalDebugInfo debug_info;
  osl::state::NumEffectState state;
};

OpenMidEndingEvalDebugModel::OpenMidEndingEvalDebugModel(
  const osl::state::NumEffectState &s,
  QObject *parent)
  : QAbstractTableModel(parent), state(s)
{
  osl::eval::ml::OpenMidEndingEval eval(state);
  debug_info = eval.debugInfo(s);
  osl::progress::ml::NewProgress new_progress(state);
  progress_value = new_progress.progress();
  headers <<
    "PIECE" <<
    "BISHOP_EXCHANGE_SILVER_KING" <<
    "ENTER_KING_DEFENSE" <<
    "KING25_EFFECT_ATTACK" <<
    "PIECE_PAIR" <<
    "PIECE_PAIR_KING" <<
    "KING_PIECE_RELATIVE" <<
    "PIECE_STAND" <<
    "KING25_EFFECT_EACH" <<
    "PTYPEX" <<
    "PTYPEY" <<
    "ROOK_MOBILITY" <<
    "BISHOP_MOBILITY" <<
    "LANCE_MOBILITY" <<
    "ROOK_EFFECT" <<
    "BISHOP_EFFECT" <<
    "PIECE_STAND_COMBINATION" <<
    "PIECE_STAND_TURN" <<
    "ROOK_PAWN" <<
    "PAWN_DROP" <<
    "PIECE_STAND_Y" <<
    "KNIGHT_CHECK" <<
    "PAWN_ADVANCE" <<
    "PAWN_PTYPEO" <<
    "PROMOTED_MINOR_PIECE" <<
    "KING_PIECE_RELATIVE_NOSUPPORT" <<
    "NON_PAWN_ATTACKED" <<
    "NON_PAWN_ATTACKED_PTYPE" <<
    "PTYPE_YY" <<
    "KING3PIECES" <<
    "BISHOP_HEAD" <<
    "KNIGHT_HEAD" <<
    "ROOK_PROMOTE_DEFENSE" <<
    "PTYPE_COUNT" <<
    "LANCE_EFFECT_PIECE" <<
    "PTYPE_Y_PAWN_Y" <<
    "BISHOP_AND_KING" <<
    "PIECE_FORK_TURN" <<
    "ROOK_SILVER_KNIGHT" <<
    "BISHOP_SILVER_KNIGHT" <<
    "KING25_EFFECT_SUPPORTED" <<
    "KING_ROOK_BISHOP" <<
    "KING_X_BLOCKED3" <<
    "GOLD_RETREAT" <<
    "SILVER_RETREAT" <<
    "ALL_GOLD" <<
    "ALL_MAJOR" <<
    "KING25_EFFECT_DEFENSE" <<
    "ANAGUMA_EMPTY" <<
    "NO_PAWN_ON_STAND" <<
    "NON_PAWN_PIECE_STAND" <<
    "PIN_PTYPE_ALL" <<
    "KING_MOBILITY" <<
    "GOLD_AND_SILVER_NEAR_KING" <<
    "PTYPE_COMBINATION" <<
    "KING25_BOTH_SIDE" <<
    "KING25_MOBILITY" <<
    "BISHOP_STAND_FILE5" <<
    "MAJOR_CHECK_WITH_CAPTURE" <<
    "SILVER_ADVANCE26" <<
    "KING25_EFFECT3" <<
    "BISHOP_BISHOP_PIECE" <<
    "ROOK_ROOK" <<
    "ROOK_ROOK_PIECE" <<
    "KING25_EFFECT_COUNT_COMBINATION" <<
    "NON_PAWN_ATTACKED_PTYPE_PAIR" <<
    "ATTACK_MAJORS_IN_BASE";

  row_headers << "opening" << "mid1" << "mid2" << "ending"
              << "opening (adjusted)" << "mid1 (adjusted)" << "mid2 (adjusted)"
              << "ending (adjusted)" << "Adjusted total";
}

int OpenMidEndingEvalDebugModel::rowCount(const QModelIndex &) const
{
  return headers.size();
}

int OpenMidEndingEvalDebugModel::columnCount(const QModelIndex &) const
{
  return row_headers.size();
}

int OpenMidEndingEvalDebugModel::progressAdjustedValue(int progress_stage,
                                                       int index) const
{
  const int progress_max = osl::progress::ml::NewProgress::maxProgress();
  const int progress = progress_value;
  const int c0 = progress_max/3, c1 = c0*2;

  if (index < osl::eval::ml::OpenMidEndingEvalDebugInfo::PROGRESS_INDEPENDENT_FEATURE_LIMIT)
  {
    if (progress_stage == 0)
      return debug_info.progress_independent_values[index] * c0;
    else
      return 0;
  }
  else
  {
    osl::MultiInt value = debug_info.stage_values[index - osl::eval::ml::OpenMidEndingEvalDebugInfo::PROGRESS_INDEPENDENT_FEATURE_LIMIT];
    if (progress < c0)
    {
      switch (progress_stage)
      {
      case 0:
        return value[0] * (c0 -progress);
      case 1:
        return value[1] * progress;
      default:
        return 0;
      }
    }
    else if (progress < c1)
    {
      switch (progress_stage)
      {
      case 1:
        return value[1] * (c1 - progress);
      case 2:
        return value[2] * (progress - c0);
      default:
        return 0;
      }
    }
    else
    {
      switch (progress_stage)
      {
      case 2:
        return value[2] * (progress_max - progress);
      case 3:
        return value[3] * (progress - c1);
      default:
        return 0;
      }
    }
  }
}

int OpenMidEndingEvalDebugModel::progressAdjustedTotal(int index) const
{
  int result = 0;
  for (int i = 0; i < 4; ++i)
  {
    result += progressAdjustedValue(i, index);
  }
  return result;
}

QVariant OpenMidEndingEvalDebugModel::data(const QModelIndex &index, int role) const
{
  if (!index.isValid())
  {
    return QVariant();
  }
  const int column = index.column();
  const int row = index.row();
  if (row > rowCount() ||
      column >  columnCount())
  {
    return QVariant();
  }

  if (role == Qt::TextAlignmentRole)
  {
    return Qt::AlignRight;
  }
  else if (role == Qt::DisplayRole)
  {
    if (column == 8)
    {
      return progressAdjustedTotal(row);
    }
    else if (column >= 4)
    {
      return progressAdjustedValue(column - 4, row);
    }
    if (row < osl::eval::ml::OpenMidEndingEvalDebugInfo::PROGRESS_INDEPENDENT_FEATURE_LIMIT)
    {
      return debug_info.progress_independent_values[row];
    }
    else
    {
      return debug_info.stage_values[row - osl::eval::ml::OpenMidEndingEvalDebugInfo::PROGRESS_INDEPENDENT_FEATURE_LIMIT][column];
    }
  }
  else
  {
    return QVariant();
  }
}

QVariant OpenMidEndingEvalDebugModel::headerData(int section,
                                                 Qt::Orientation orientation,
                                                 int role) const
{
  if (role != Qt::DisplayRole)
  {
    return QVariant();
  }

  if (orientation == Qt::Vertical && section < headers.size())
  {
    return headers[section];
  }
  else if (orientation == Qt::Horizontal && section < row_headers.size())
  {
    return row_headers[section];
  }
  return QVariant();
}

void OpenMidEndingEvalDebugModel::setStatus(const osl::state::SimpleState &s_state)
{
  state = osl::state::NumEffectState(s_state);
  osl::eval::ml::OpenMidEndingEval eval(state);
  debug_info = eval.debugInfo(state);
  osl::progress::ml::NewProgress new_progress(state);
  progress_value = new_progress.progress();
  emit dataChanged(createIndex(0, 0), createIndex(0, headers.size()));
}

void OpenMidEndingEvalDebug::setStatus(const osl::state::SimpleState &state)
{
  model->setStatus(state);
}

OpenMidEndingEvalDebug::OpenMidEndingEvalDebug(const osl::state::NumEffectState &s,
			     QWidget *parent, const char *name)
  : QWidget(parent, name)
{
  model = new OpenMidEndingEvalDebugModel(s, this);
  QTableView *view = new QTableView(this);
  view->setSortingEnabled(true);
  QSortFilterProxyModel *proxy_model = new QSortFilterProxyModel(this);
  proxy_model->setSourceModel(model);
  view->setModel(proxy_model);
  QHBoxLayout *layout = new QHBoxLayout(this);
  layout->addWidget(view);
}

OpenMidEndingEvalDebugDialog::OpenMidEndingEvalDebugDialog(
  const osl::state::SimpleState &s,
  QWidget *parent, const char *name)
  : QDialog(parent, name)
{
  QVBoxLayout *layout = new QVBoxLayout(this);
  debug = new OpenMidEndingEvalDebug(osl::state::NumEffectState(s), this);
  layout->addWidget(debug);

  QPushButton *button = new QPushButton(this);
  button->setText("&OK");
  layout->addWidget(button);
  connect(button, SIGNAL(clicked()), this, SLOT(accept()));
}

void OpenMidEndingEvalDebugDialog::setStatus(
  const osl::state::SimpleState &state,
  const osl::stl::vector<osl::Move> &,
  int, osl::Move)
{
  debug->setStatus(state);
}

