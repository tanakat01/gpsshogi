#ifndef _ANALYSIS_VIEWER_H
#define _ANALYSIS_VIEWER_H
#include <qwidget.h>
#include "osl/state/simpleState.h"
#include "osl/state/hashEffectState.h"
#include "osl/search/simpleHashTable.h"

class QListView;

class AnalysisViewer : public QWidget
{
public:
  AnalysisViewer(QWidget *parent = 0, const char *name = 0);
  virtual QSize sizeHint() const;
  void analyze(const osl::state::SimpleState& s);
private:
  void bestMoves(osl::search::SimpleHashTable& table,
		 osl::state::HashEffectState& hState);
  int getLeafValue(osl::search::SimpleHashTable& table,
		   osl::state::HashEffectState& hState);

  QListView *moveList;
  QListView *bestList;
  osl::state::SimpleState state;

  int tableSize;
  int hashLimit;
  int searchLimit;
};

#endif // _ANALYSIS_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
