#ifndef _KIFU_VIEWER_H
#define _KIFU_VIEWER_H
#include "boardTabChild.h"
#include "osl/numEffectState.h"
#include "osl/record/searchInfo.h"
#include "osl/hashKey.h"
#include "kifuFile.h"
#include <QFile>
#include <QMutex>
#include <QTreeWidget>
#include <qdialog.h>
#include <qlabel.h>
#include <vector>
#include <mutex>

class MoveList;
class QTableWidget;
class QListWidget;
class QTimer;
class QTextBrowser;

class KifuViewer : public BoardTabChild
{
Q_OBJECT
public:
  KifuViewer(QWidget *parent = 0);
  ~KifuViewer();
  void forward();
  void backward();
  void open(const osl::SimpleState& state,
	    const std::vector<osl::Move>& board_moves);
  void open(const osl::SimpleState& state,
	    const std::vector<osl::Move>& board_moves,
	    const std::vector<int>& consumed_time);
  void open(KifuFile *file);
  void toInitialState();
  void toLastState();
  void watchFile(bool enable);

  int moveCount() const {
    return index + 1;
  }
  osl::NumEffectState getStateAndMovesToCurrent(std::vector<osl::Move> &moves);
  const KifuFile *getKifuFile();
  QString getFilename() {
    return filename;
  }
  QWidget *moveGenerateDialog();
  static void setAnalyzeOnline(bool enable);
  void analyze();
  void setAutoSaveFile(const QString& filename);
public slots:
  void updateIndex(int i);
  void openEvalGraph(bool force);
  void updateStatusForAnalysis();
  void prepareUpdateForAnalysis(const osl::SimpleState &state,
				const std::vector<osl::Move> &moves,
				int limit, osl::Move next_move);
protected:
  osl::Move getNextMove();
private slots:
  void boardMoved(osl::Move move);
  void updateTime();
  void reloadFile();
  void stopAnalysisOnline();
signals:
  void stateReset();  
  void indexUpdate(int);  
  void analyzeOnlineDisabled();
private:
  int consumedTime(osl::Player player) const;
  QString secondToTime(int time);
  void updateStateToIndex(int n);
  void updateState();
  void resetState();
  void clearState();
  void doAutoSaveMoves();

  MoveList *list;
  QTableWidget *timeView;
  QListWidget *players;
  QListWidget *moveInfoView;
  QTextBrowser *commentView;
  QTimer *timer;
  uint lastReadTime;
  int index;
  std::vector<osl::Move> manualMoves;
  int manualIndex;
  std::vector<QString> comments;
  std::vector<osl::record::SearchInfo> move_info;
  std::vector<int> move_eval;
  std::vector<double> move_progress;
  QString filename;
  std::unique_ptr<KifuFile> kifuFile;
  QMutex kifuFileMutex;
  std::unique_ptr<QFile> autoSaveFile;
  bool ignoreMoveSignal;
  static volatile bool analyzeOnlineEnabled, stateForAnalysisChanged;
  volatile bool watchFileEnabled;
  struct AnalysisOnlineThread;
  static std::unique_ptr<AnalysisOnlineThread> thread;
  static std::unique_ptr<osl::NumEffectState> stateForAnalysis;
public:
  class AnalysisOnlineDialog;
  static AnalysisOnlineDialog *analysisOnlineDialog;
};

class KifuViewer::AnalysisOnlineDialog
  : public QDialog, public osl::misc::Align16New
{
Q_OBJECT
  QLabel *status;
  QTreeWidget *pvList;
  QTextCodec *codec;
  osl::NumEffectState root;
  osl::HashKey root_key;
  osl::Move cur_move;
  size_t node_count;
  double elapsed, memory;
  static QRect lastGeometry;
protected:
  void contextMenuEvent(QContextMenuEvent *event);
public:
  volatile bool closed;
  explicit AnalysisOnlineDialog(const osl::NumEffectState& state, 
				QWidget *parent = 0);
  void updateStatus();
  void setState(const osl::NumEffectState& state)
  {
    root = state;
    root_key = osl::HashKey(state), 
    node_count = 0;
    elapsed = memory = 0;
    pvList->setUpdatesEnabled(false);
    pvList->clear();
    pvList->setUpdatesEnabled(true);
  }
  void emitRootMoveSignal(osl::HashKey key, osl::Move cur) {
    emit rootMoveSignal(key.signature(), cur.intValue());
  }
  void emitTimeInfoSignal(osl::HashKey key, unsigned long node_count, double elapsed) {
    emit timeInfoSignal(key.signature(), node_count, elapsed);
  }
  void emitHashInfoSignal(osl::HashKey key, double ratio) {
    emit hashInfoSignal(key.signature(), ratio);
  }
  void emitRootForcedMoveSignal(osl::HashKey key, osl::Move the_move) {
    emit rootForcedMoveSignal(key.signature(), the_move.intValue());
  }
  void emitRootLossByCheckmateSignal(osl::HashKey key) {
    emit rootLossByCheckmateSignal(key.signature());
  }
  void emitShowPV(const osl::HashKey& key,
		  int depth, unsigned long node_count, double elapsed, int value,
		  const std::vector<osl::Move>& pv);
  void showPV(unsigned long key,
	      int depth, unsigned long node_count, double elapsed, int value,
	      const std::vector<osl::Move>& pv, const char *additional_message,
	      const std::vector<char> *pv_threatmate);
public slots:
  void showPVInt(unsigned long key,
	      int depth, unsigned long node_count, double elapsed, int value,
	      QString);
  void rootMove(unsigned long key, int cur_move)
  {
    if (closed || key != root_key.signature())
      return;
    this->cur_move = osl::Move::makeDirect(cur_move);
    // Too many rootMove() can be called in a short period.
    // Thus, updateStatus() will be delayed until timeInfo() comes.
    // updateStatus();
  }
  void rootForcedMove(unsigned long key, int the_move)
  {
    if (closed || key != root_key.signature())
      return;
    std::vector<osl::Move> pv;
    pv.push_back(osl::Move::makeDirect(the_move));
    showPV(key, 100, this->node_count, this->elapsed, 0, pv, " (forced move)", nullptr);
  }
  void rootLossByCheckmate(unsigned long key)
  {
    if (closed || key != root_key.signature())
      return;
    std::vector<osl::Move> pv;
    showPV(key, 100, this->node_count, this->elapsed, -10000000, pv, "(loss by checkmate)", nullptr);
  }	      
  void timeInfo(unsigned long key, unsigned long node_count, double elapsed)
  {
    if (closed || key != root_key.signature())
      return;
    this->node_count = node_count;
    this->elapsed = elapsed;
    updateStatus();
  }
  void hashInfo(unsigned long key, double ratio)
  {
    if (closed || key != root_key.signature())
      return;
    memory = ratio*100;
  }
  void showEvent(QShowEvent *event)
  {
    setGeometry(lastGeometry);
    if (geometry().width() < 100 || geometry().height() < 100)
      resize(std::max(geometry().width(), 100), 
	     std::max(geometry().height(),100));
    QDialog::showEvent(event);
  }
  void hideEvent(QHideEvent *event)
  {
    lastGeometry = geometry();
    QDialog::hideEvent(event);
  }
  void onCopyToClipBoard();
signals:
  void showPVSignal(unsigned long key,
		    int depth, unsigned long node_count, double elapsed, int value,
		    QString);
  void rootMoveSignal(unsigned long, int cur);
  void timeInfoSignal(unsigned long, unsigned long node_count, double elapsed);
  void hashInfoSignal(unsigned long, double ratio);
  void rootForcedMoveSignal(unsigned long, int the_move);
  void rootLossByCheckmateSignal(unsigned long);
};

#endif // _KIFU_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
