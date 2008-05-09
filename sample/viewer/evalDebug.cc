#include "evalDebug.h"

#include <QAbstractTableModel>
#include <QTableView>
#include <QPushButton>
#include <QVBoxLayout>
#include <QTableWidget>
#include "osl/state/numEffectState.h"
#include "osl/eval/progressEval.h"
#include "osl/eval/endgame/attackDefense.h"
#include "osl/eval/endgame/kingPieceValues.h"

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
  osl::eval::ProgressDebugInfo debugInfo() const { return debug_info; }
  const osl::state::NumEffectState &getState() const { return state; }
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
  debug_info = eval.debugInfo(state);
  headers << "Eval" << "Opening" << "Endgame"
	  << "Progress bonus" << "Progress Independent"
	  << "Progress Dependent" << "Minor Pieces";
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
  debug_info = eval.debugInfo(nstate);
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
  detail = new QTableWidget(this);
  connect(view, SIGNAL(clicked(const QModelIndex &)),
	  this, SLOT(itemClicked(const QModelIndex &)));
  view->setModel(model);
  layout->addWidget(view);
  layout->addWidget(detail, 1);
}

void EvalDebug::setStatus(const osl::state::SimpleState &state)
{
  model->setStatus(state);
  detail->clear();
}

void EvalDebug::itemClicked(const QModelIndex &index)
{
  if (index.column() == 2)
  {
    detail->clear();
    detail->setRowCount(9);
    detail->setColumnCount(9);
    const osl::state::SimpleState &state = static_cast<osl::state::SimpleState>(model->getState());
    osl::container::PieceValues values;
    //osl::eval::endgame::KingPieceValues<osl::eval::endgame::AttackKing>::setValues(state, values);
    osl::eval::endgame::AttackDefense::setValues(state, values);
    for (size_t i = 0; i < values.size(); ++i)
    {
      const osl::Piece piece = state.getPieceOf (i);
      if (piece.isOnBoard())
      {
	detail->setItem(piece.position().y() - 1, 9 - piece.position().x(),
			new QTableWidgetItem(tr("%1").arg(values[i])));
      }
    }
  }
  if (index.column() == 3)
  {
    detail->clear();
    detail->setRowCount(2);
    detail->setColumnCount(4);

    QStringList row_header, column_header;
    row_header << "WHITE" << "BLACK";
    column_header << "Danger" << "Defense" << "" << "";
    detail->setHorizontalHeaderLabels(column_header);
    detail->setVerticalHeaderLabels(row_header);

    const osl::eval::ProgressDebugInfo debug_info = model->debugInfo();
    QTableWidgetItem *white_danger =
      new QTableWidgetItem(tr("%1").arg(debug_info.white_danger));
    QTableWidgetItem *white_defense =
      new QTableWidgetItem(tr("%1").arg(debug_info.white_defense));
    QTableWidgetItem *black_danger =
      new QTableWidgetItem(tr("%1").arg(debug_info.black_danger));
    QTableWidgetItem *black_defense =
      new QTableWidgetItem(tr("%1").arg(debug_info.black_defense));
    QTableWidgetItem *bonus_formula =
      new QTableWidgetItem(tr("%1 - %2 / 2 - %3 + %4 / 2").
			   arg(debug_info.white_danger).
			   arg(debug_info.white_defense).
			   arg(debug_info.black_danger).
			   arg(debug_info.black_defense));

    QTableWidgetItem *bonus =
      new QTableWidgetItem(tr("%1").
			   arg(debug_info.white_danger - 
			       debug_info.white_defense / 2
			       - debug_info.black_danger
			       + debug_info.black_defense / 2));

    detail->setItem(0, 0, white_danger);
    detail->setItem(0, 1, white_defense);
    detail->setItem(1, 0, black_danger);
    detail->setItem(1, 1, black_defense);
    detail->setItem(0, 3, bonus_formula);
    detail->setItem(1, 3, bonus);
  }
  if (index.column() == 4)
  {
    detail->clear();
    detail->setRowCount(1);
    detail->setColumnCount(6);

    QStringList column_header;
    column_header << "Mobility" << "Two Rooks" << "Knight CHeck"
		  << "Rook Rank" << "King Enter" << "Middle King";
    detail->setHorizontalHeaderLabels(column_header);
    const osl::eval::ProgressDebugInfo debug_info = model->debugInfo();
    detail->setItem(0, 0,
		    new QTableWidgetItem(tr("%1").arg(debug_info.mobility_bonus)));
    detail->setItem(0, 1,
		    new QTableWidgetItem(tr("%1").arg(debug_info.two_rook_bonus)));
    detail->setItem(0, 2,
		    new QTableWidgetItem(tr("%1").arg(debug_info.knight_check_bonus)));
    detail->setItem(0, 3,
		    new QTableWidgetItem(tr("%1").arg(debug_info.rook_rank_bonus)));
    detail->setItem(0, 4,
		    new QTableWidgetItem(tr("%1").arg(debug_info.enter_king_bonus)));
    detail->setItem(0, 5,
		    new QTableWidgetItem(tr("%1").arg(debug_info.middle_king_bonus)));
  }
  if (index.column() == 5)
  {
    detail->clear();
    detail->setRowCount(1);
    detail->setColumnCount(2);

    QStringList column_header;
    column_header << "King8 Attack" << "Pin";
    detail->setHorizontalHeaderLabels(column_header);
    const osl::eval::ProgressDebugInfo debug_info = model->debugInfo();
    detail->setItem(0, 0,
		    new QTableWidgetItem(tr("%1").arg(debug_info.king8_attack_bonus)));
    detail->setItem(0, 1,
		    new QTableWidgetItem(tr("%1").arg(debug_info.pin_bonus)));
  }
  if (index.column() == 6)
  {
    detail->clear();
    detail->setRowCount(1);
    detail->setColumnCount(4);

    QStringList column_header;
    column_header << "Pawn" << "Lance" << "Knight" << "Gold";
    detail->setHorizontalHeaderLabels(column_header);
    const osl::eval::ProgressDebugInfo debug_info = model->debugInfo();
    detail->setItem(0, 0,
		    new QTableWidgetItem(tr("%1").arg(debug_info.minor_piece_bonus_info.pawn_bonus)));
    detail->setItem(0, 1,
		    new QTableWidgetItem(tr("%1").arg(debug_info.minor_piece_bonus_info.lance_bonus)));
    detail->setItem(0, 2,
		    new QTableWidgetItem(tr("%1").arg(debug_info.minor_piece_bonus_info.knight_bonus)));
    detail->setItem(0, 3,
		    new QTableWidgetItem(tr("%1").arg(debug_info.minor_piece_bonus_info.gold_bonus)));
  }
  detail->resizeColumnsToContents();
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
