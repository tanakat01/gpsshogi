#ifndef _VIEWER_H
#define _VIEWER_H
#include <qwidget.h>
#include "osl/state/simpleState.h"
#include "osl/stl/vector.h"

namespace gpsshogi
{
  namespace gui
  {
    class Board;
  }
}

class MoveList;
class AnalysisViewer;
class CheckmateViewer;

class Viewer : public QWidget
{
Q_OBJECT
public:
  Viewer(QWidget *parent = 0, const char *name = 0);
  int evalState();
  int moveCount() const { return index + 1; }
  osl::Player turn() const { return sstate.getTurn(); }
signals:
  void statusChanged();
public slots:
  void open(std::string& fileName);
  void open();
  void move(osl::Move m);
  void setState(osl::state::SimpleState state);
  void forward();
  void backward();
  void toInitialState();
  void analyze();
  void checkmateSearch();
  void toggleOrientation();
private slots:
  void updateIndex(int i);
private:
  gpsshogi::gui::Board *board;
  MoveList *list;
  AnalysisViewer *analysisViewer;
  CheckmateViewer *checkmateViewer;

  osl::SimpleState initialState;
  osl::vector<osl::Move> moves;

  osl::SimpleState sstate;
  int index;
};
#endif // _VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
