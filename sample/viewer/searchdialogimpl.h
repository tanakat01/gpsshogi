#ifndef _SEARCH_DIALOG_IMPL_H
#define _SEARCH_DIALOG_IMPL_H
#include "searchdialog.h"

class SearchDialogImpl : public SearchDialog
{
  Q_OBJECT
public:
  SearchDialogImpl(const QStrList *list,
		   int algorithmIndex,
		   int depthLimit, int initialDepthLimit,
		   int deepningStep, int nodeLimit,
		   int tableSizeLimit, int tableRecordLimit,
		   int searchTime,
		   QWidget *parent = 0, const char *name = 0);
private slots:
  void setDefaultValue();
  void resetValue();
private:
  int algorithmIndex;
  int depthLimit;
  int initialDepthLimit;
  int deepningStep;
  int nodeLimit;
  int tableSizeLimit;
  int tableRecordLimit;
  int searchTime;

public:
  static const int DEFAULT_NODE_DEPTH_LIMIT = 2000;
  static const int DEFAULT_NODE_INITIAL_DEPTH_LIMIT = 600;
  static const int DEFAULT_NODE_DEEPNING_STEP = 200;
  static const int DEFAULT_NODE_LIMIT = 1600000;

  static const int DEFAULT_TABLE_SIZE_LIMIT = 5000000;
  static const int DEFAULT_TABLE_RECORD_LIMIT = -5;
  static const int DEFAULT_TIME = 120;
};

#endif // _SEARCH_DIALOG_IMPL_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
