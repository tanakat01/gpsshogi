#ifndef _PROBLEM_ANALIZER_H
#define _PROBLEM_ANALIZER_H
#include "tabchild.h"

class AnalysisViewer;
class QPushButton;
class QListView;

class ProblemAnalyzer : public TabChild
{
Q_OBJECT
public:
  ProblemAnalyzer(QWidget *parent = 0, const char *name = 0);
  void forward();
  void backward();
  void toInitialState();
  void toLastState();
  int moveCount() const;
  osl::Player turn() const;
  const osl::state::SimpleState& getState() const;
  void toggleOrientation();
  osl::state::SimpleState getStateAndMovesToCurrent(osl::stl::vector<osl::Move> &moves);

  bool analyze();
signals:
  void statusChanged();
private slots:
  void analyzeSlot();
  void skip();
private:
  bool analyzeOne(bool show_dialog);

  AnalysisViewer *analysisViewer;
  QListView *moveTree;
  QPushButton *button;
  QPushButton *skipButton;
  QString dirName;
  QStringList files;
  int index;
};

#endif // _PROBLEM_ANALIZER_H
			// ;;; Local Variables:
			// ;;; mode:c++
			// ;;; c-basic-offset:2
			// ;;; End:
