#include "kifuViewer.h"
#include "moveList.h"

#include "gpsshogi/gui/board.h"
#include "moveGeneratorDialog.h"
#include "kifuAnalyzer.h"
#include "dualEvaluationDialog.h"

#include "osl/record/csaRecord.h"
#include "osl/record/csaString.h"
#include "osl/record/csaIOError.h"
#include "osl/record/kisen.h"
#include "osl/apply_move/applyMove.h"

#include "gpsshogi/gui/util.h"

#include <qlayout.h>
#if QT_VERSION >= 0x040000
#include <Q3ListBox>
#include <Q3ListView>
#include <QDateTime>
#else
#include <qlistbox.h>
#include <qlistview.h>
#define Q3ListViewItem QListViewItem
#endif
#include <qtextcodec.h>
#include <qtimer.h>
#include <qfile.h>
#include <qfileinfo.h>
#include <qtextstream.h>
#include <qtextbrowser.h>
#include <qmessagebox.h>

KifuViewer::KifuViewer(QWidget *parent, const char *name)
  : BoardTabChild(parent, name), lastReadTime(0),
    index(-1), manualIndex(-1), ignoreMoveSignal(false)
{
  list = new MoveList(this);
  players = new Q3ListBox(this);
  timeView = new Q3ListView(this);
  timeView->addColumn("");
  timeView->addColumn(QString::fromUtf8("消費時間"));
  timeView->setColumnAlignment(1, Qt::AlignRight);
  timeView->setSorting(-1);
  moveInfoView = new Q3ListBox(this);
  commentView = new QTextBrowser(this);
  updateTime();

  QVBoxLayout *eastLayout = new QVBoxLayout;
  eastLayout->addWidget(players);
  eastLayout->addWidget(timeView);
  eastLayout->addWidget(moveInfoView, 1);
  eastLayout->addWidget(commentView, 1);
  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(list);
  mainLayout->addWidget(board);
  mainLayout->addLayout(eastLayout);

  timer = new QTimer(this);

  connect(list, SIGNAL(selected(int)),
	  this, SLOT(updateIndex(int)));
  connect(board, SIGNAL(moved(osl::Move)),
	  this, SLOT(boardMoved(osl::Move)));
  connect(board, SIGNAL(statusChanged()),
	  this, SLOT(updateTime()));
  connect(board, SIGNAL(statusChanged()),
	  this, SLOT(notifyState()));
  connect(timer, SIGNAL(timeout()),
	  this, SLOT(reloadFile()));
}

void KifuViewer::forward()
{
  if (index >= (int) list->numMoves() - 1)
    return;

  if (manualMoves.size() > 0)
  {
    updateStateToIndex(index);
  }

  manualMoves.clear();

  osl::Move move = list->getMove(++index);

  if (!move.isPass())
  {
    list->setSelected(index, true);
    list->ensureCurrentVisible();
    ignoreMoveSignal = true;
    board->move(move);
    ignoreMoveSignal = false;
  }
  manualIndex = -1;
  emit indexUpdate(index);
}

void KifuViewer::backward()
{
  if (manualIndex > 0)
  {
    manualIndex--;
    manualMoves.pop_back();
    updateState();
    return;
  }
  else if (manualIndex == 0)
  {
    manualIndex = -1;
    manualMoves.clear();
    updateState();
    return;
  }

  if (index < 0)
  {
    return;
  }

  updateStateToIndex(--index);
  emit indexUpdate(index);
}

void KifuViewer::updateStateToIndex(int n)
{
  if (n < (int)list->numMoves())
  {
    osl::state::SimpleState state(initialState);
    for (int i = 0; i <= n; i++)
    {
      osl::ApplyMoveOfTurn::doMove(state, list->getMove(i));
    }
    board->setState(state);
    list->setSelected(index, true);
    list->ensureCurrentVisible();
  }
}

void KifuViewer::updateState()
{
  osl::state::SimpleState state(initialState);
  for (int i = 0; i <= index; i++)
  {
    osl::ApplyMoveOfTurn::doMove(state, list->getMove(i));
  }
  for (int i = 0; i <= manualIndex && i < (int)manualMoves.size(); i++)
  {
    osl::ApplyMoveOfTurn::doMove(state, manualMoves[i]);
  }
  board->setState(state);
  if (index == -1)
  {
    list->setSelected(0, true);
    list->ensureCurrentVisible();
  }
  list->setSelected(index, true);
  list->ensureCurrentVisible();
}

void KifuViewer::boardMoved(osl::Move move)
{
  if (ignoreMoveSignal)
    return;
  if (move == list->getMove(index + 1) && manualMoves.size() == 0)
  {
    index++;
  }
  else
  {
    manualMoves.push_back(move);
    manualIndex = manualMoves.size() - 1;
  }
}

void KifuViewer::updateTime()
{
  timeView->clear();
  new Q3ListViewItem(timeView, QString::fromUtf8("後手  "),
		     secondToTime(consumedTime(osl::WHITE)));
  new Q3ListViewItem(timeView, QString::fromUtf8("先手  "),
		     secondToTime(consumedTime(osl::BLACK)));
  moveInfoView->clear();
  if (0 <= index && manualIndex == -1)
  {
    if (index < (int) comments.size())
      commentView->setText(comments[index]);
    if (index < (int) move_info.size())
    {
      const osl::record::SearchInfo& info = move_info[index];
      moveInfoView->insertItem
	(new Q3ListBoxText(QString::fromUtf8("評価値 ")
			   +QString("%1").arg(info.value)));
      for (size_t i=0; i<info.moves.size(); ++i)
	moveInfoView->insertItem(gpsshogi::gui::Util::moveToString(info.moves[i]));
    }
  }
}

int KifuViewer::consumedTime(osl::Player player) const
{
  int time = 0;
  for (int i = (player == osl::BLACK) ? 0 : 1; i <= index; i += 2)
  {
    time += list->getTime(i);
  }
  return time;
}

QString KifuViewer::secondToTime(int time)
{
  int hour = 0;
  int min = 0;
  int second = time;

  if (second >= 60)
  {
    min = second / 60;
    second = second % 60;
    if (min >= 60)
    {
      hour = min / 60;
      min = min % 60;
    }
  }
  QString str;
  str.sprintf("%2d %s", second, "秒");
  if (min > 0 || hour > 0)
  {
    QString minStr;
    minStr.sprintf("%2d %s ", min, "分");
    str.prepend(minStr);
    if (hour > 0)
    {
      QString hourStr;
      hourStr.sprintf("%2d %s ", hour, "時間");
      str.prepend(hourStr);
    }
  }
  return str;
}

void KifuViewer::reloadFile()
{
  if (filename.endsWith(".csa"))
  {
    QFile f(filename);
    QFileInfo fileInfo(f);
    uint last_time = fileInfo.lastModified().toTime_t();
    if (last_time > lastReadTime)
      lastReadTime = last_time;
    else
      return;
    if (! f.open(IO_ReadOnly))
      return;

    QTextStream stream(&f);
    QString content = stream.read();
    content.truncate(content.findRev('\n') + 1);
    osl::record::csa::CsaString csa(content.ascii());
    osl::stl::vector<osl::Move> moves;
    osl::stl::vector<int> consumed_time;
    osl::stl::vector<std::string> raw_comments;
    const osl::record::Record &record = csa.getRecord();
    record.getMoves(moves, consumed_time);
    open(csa.getInitialState(), moves, consumed_time);
    record.getMoves(moves, consumed_time, raw_comments, move_info);
    toLastState();
    filename = f.name(); // fixme
    f.close();
    setMoveComments(raw_comments);
    players->insertItem(new Q3ListBoxText(QString::fromUtf8("先手: ") +
					  record.getPlayer(osl::BLACK).c_str()));
    players->insertItem(new Q3ListBoxText(QString::fromUtf8("後手: ") +
					  record.getPlayer(osl::WHITE).c_str()));
    openEvalGraph(false);
  }
}

void KifuViewer::resetState()
{
  comments.clear();
  move_info.clear();
  players->clear();
  list->clear();
  manualMoves.clear();
  index = -1;
  manualIndex = -1;
  emit stateReset();
}

void KifuViewer::setMoveComments(const osl::stl::vector<std::string>& raw_comments)
{
  QTextCodec *codec = QTextCodec::codecForName("EUC-JP");
  for (size_t i = 0; i < raw_comments.size(); i++)
  {
    const std::string& comment = raw_comments[i];
    comments.push_back(codec->toUnicode(comment.c_str(),
					comment.length()));
  }
}

void KifuViewer::openEvalGraph(bool force)
{
  int move_info_count=0;
  if (! force)
  {
    for (size_t i=0; i< move_info.size(); ++i)
      if (move_info[i].value)
	++move_info_count;
  }
  if (force || move_info_count > 0)
  {
    DualEvaluationDialog *eval = new DualEvaluationDialog(this);
    eval->setInfo(move_info);
    connect(this, SIGNAL(indexUpdate(int)), eval, SLOT(setIndex(int)));
    connect(eval, SIGNAL(selected(int)), this, SLOT(updateIndex(int)));
    connect(this, SIGNAL(stateReset()), eval, SLOT(accept()));
    eval->show();
  }
}

void KifuViewer::open(const std::string& name)
{
  resetState();
  filename = QString(name.c_str());
  boost::scoped_ptr<osl::record::csa::CsaFile> csaFile;
  try {
    csaFile.reset(new osl::record::csa::CsaFile(name));
  }
  catch (osl::CsaIOError&)
  {
    QMessageBox::warning(this, "File Open Error", "bad csa file");
    return;
  }
  
  initialState = csaFile->getInitialState();
  const osl::record::Record &record = csaFile->getRecord();
  osl::stl::vector<osl::Move> allMove;
  osl::stl::vector<int> time;
  osl::stl::vector<std::string> raw_comments;
  record.getMoves(allMove, time, raw_comments, move_info);
  setMoveComments(raw_comments);
  board->setState(initialState);
  list->setState(initialState, allMove, time);
  players->insertItem(new Q3ListBoxText(QString::fromUtf8("先手: ") +
					record.getPlayer(osl::BLACK).c_str()));
  players->insertItem(new Q3ListBoxText(QString::fromUtf8("後手: ") +
					record.getPlayer(osl::WHITE).c_str()));
  openEvalGraph(false);
}

void KifuViewer::open(const std::string& name, int kisenIndex)
{
  resetState();
  filename = QString(name.c_str());
  osl::stl::vector<osl::Move> allMove;
  osl::stl::vector<int> t;

  if (name.substr(name.length() - 4) == ".kpf")
  {
    osl::record::KisenPlusFile kisenPlusFile(name);
    kisenPlusFile.getMoves(kisenIndex, allMove, t);
    initialState = kisenPlusFile.getInitialState();
  }
  else
  {
    osl::record::KisenFile kisenFile(name);
    allMove = kisenFile.getMoves(kisenIndex);
    t = osl::stl::vector<int>(allMove.size(), 1);
    initialState = kisenFile.getInitialState();
  }
  osl::record::KisenIpxFile ipx(name.substr(0, name.length() - 3) + "ipx");
  QTextCodec *codec = QTextCodec::codecForName("Shift-JIS");
  std::string black = ipx.getPlayer(kisenIndex, osl::BLACK);
  std::string white = ipx.getPlayer(kisenIndex, osl::WHITE);
  players->insertItem(new Q3ListBoxText(QString::fromUtf8("先手: ") +
				       codec->toUnicode(black.c_str(),
							black.length())));
  players->insertItem(new Q3ListBoxText(QString::fromUtf8("後手: ") +
				       codec->toUnicode(white.c_str(),
							white.length())));

  board->setState(initialState);
  list->setState(initialState, allMove, t);
}

void KifuViewer::open(const osl::state::SimpleState& state,
		      const osl::stl::vector<osl::Move>& board_moves)
{
  osl::stl::vector<int> t(board_moves.size(), 1);
  open(state, board_moves, t);
}

void KifuViewer::open(const osl::state::SimpleState& state,
		      const osl::stl::vector<osl::Move>& board_moves,
		      osl::stl::vector<int>& consumed_time)
{
  resetState();
  initialState = state;
  filename = "";
  board->setState(initialState);
  list->setState(initialState, board_moves, consumed_time);
}

void KifuViewer::watchFile(bool enable)
{
  if (enable && !timer->isActive())
  {
    timer->start(1000, false);
  }
  else if (!enable && timer->isActive())
  {
    timer->stop();
  }
}

osl::state::SimpleState KifuViewer::getStateAndMovesToCurrent(osl::stl::vector<osl::Move> &m)
{
  for (int i = 0; i <= index; i++)
  {
    m.push_back(list->getMove(i));
  }
  for (int i = 0; i <= manualIndex; i++)
  {
    m.push_back(manualMoves[i]);
  }
  return initialState;
}

void KifuViewer::toInitialState()
{
  manualMoves.clear();
  index = -1;
  manualIndex = -1;
  updateState();
  emit indexUpdate(index);
}

void KifuViewer::toLastState()
{
  manualMoves.clear();
  manualIndex = -1;
  index = list->numMoves() - 1;
  updateState();
  emit indexUpdate(index);
}

void KifuViewer::updateIndex(int i)
{
  manualMoves.clear();
  manualIndex = -1;
  index = i;
  updateStateToIndex(i);
  emit indexUpdate(i);
}

QWidget *KifuViewer::moveGenerateDialog()
{
  MoveGeneratorDialog *dialog
    = (MoveGeneratorDialog *)BoardTabChild::moveGenerateDialog();
  if (dialog)
    connect(this, SIGNAL(statusChanged(const osl::state::SimpleState &,
				       const osl::stl::vector<osl::Move> &,
				       int, osl::Move)),
	    dialog, SLOT(setStatus(const osl::state::SimpleState &,
				   const osl::stl::vector<osl::Move> &,
				   int, osl::Move)));
  return dialog;
}

osl::Move KifuViewer::getNextMove()
{
  return list->getMove(index + 1);
}

void KifuViewer::analyze()
{
  osl::vector<osl::Move> moves;
  for (size_t i = 0; i < list->numMoves(); i++)
  {
    moves.push_back(list->getMove(i));
  }

  KifuAnalyzer *analyzer = new KifuAnalyzer(initialState, moves);
  analyzer->show();
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
