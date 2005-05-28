#ifndef _KIFU_VIEWER_H
#define _KIFU_VIEWER_H
#include "boardTabChild.h"
#include "osl/state/simpleState.h"

class MoveList;
class QListBox;
class QListView;
class QTimer;
class BigramList;

class KifuViewer : public BoardTabChild
{
Q_OBJECT
public:
  KifuViewer(QWidget *parent = 0, const char *name = 0);
  void forward();
  void backward();
  void open(const std::string &filename);
  void open(const std::string &filename, int index);
  void open(const osl::state::SimpleState& state, const osl::stl::vector<osl::Move>& board_moves);
  void open(const osl::state::SimpleState& state,
	    const osl::stl::vector<osl::Move>& board_moves,
	    osl::stl::vector<int>& consumed_time);
  void toInitialState();
  void toLastState();
  void watchFile(bool enable);

  int moveCount() const {
    return index + 1;
  }
  osl::state::SimpleState getStateAndMovesToCurrent(osl::stl::vector<osl::Move> &moves);
  QString getFilename() {
    return filename;
  }
  QWidget *moveGenerateDialog();

public slots:
  void updateIndex(int i);
private slots:
  void boardMoved(osl::Move move);
  void updateTime();
  void reloadFile();
  void notifyState();
signals:
  void statusChanged(const osl::state::SimpleState &state,
		     const osl::stl::vector<osl::Move> &moves,
		     int limit);
private:
  int consumedTime(osl::Player player) const;
  QString secondToTime(int time);
  void updateStateToIndex(int n);
  void updateState();
  void resetState();

  MoveList *list;
#ifdef VIEW_BIGRAM_MOVES
  BigramList *turnList;
  BigramList *noturnList;
#endif
  QListView *timeView;
  QListBox *players;
  QTimer *timer;
  uint lastReadTime;
  int index;
  osl::stl::vector<osl::Move> manualMoves;
  int manualIndex;
  QString filename;
  bool ignoreMoveSignal;
};

#endif // _KIFU_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
