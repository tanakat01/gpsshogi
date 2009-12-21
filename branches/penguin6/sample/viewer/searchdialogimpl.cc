#include "searchdialogimpl.h"

#include <qglobal.h>
#include <qcombobox.h>
#include <qpushbutton.h>
#include <qspinbox.h>

SearchDialogImpl::SearchDialogImpl(const QStringList *list,
				   int algorithmIndex,
				   int depthLimit, int initialDepthLimit,
				   int deepningStep, int nodeLimit,
				   int tableSizeLimit, int tableRecordLimit,
				   int checkmateNodeLimit,
				   int searchTime,
				   QWidget *parent, const char *name)
  : QDialog(parent, name),
    algorithmIndex(algorithmIndex),
    depthLimit(depthLimit), initialDepthLimit(initialDepthLimit),
    deepningStep(deepningStep), nodeLimit(nodeLimit),
    tableSizeLimit(tableSizeLimit), tableRecordLimit(tableRecordLimit),
    checkmateNodeLimit(checkmateNodeLimit),
    searchTime(searchTime)
{
  setupUi(this);
#if QT_VERSION >= 0x040000
  searchPlayerComboBox->insertItems(0, *list);
#else
  searchPlayerComboBox->insertStringList(*list);
#endif
  connect(defaultButton, SIGNAL(clicked()), this, SLOT(setDefaultValue()));
  connect(resetButton, SIGNAL(clicked()), this, SLOT(resetValue()));
  resetValue();
}

void SearchDialogImpl::setDefaultValue()
{
  searchPlayerComboBox->setCurrentItem(0);
  depthLimitBox->setValue(DEFAULT_NODE_DEPTH_LIMIT);
  initialDepthLimitBox->setValue(DEFAULT_NODE_INITIAL_DEPTH_LIMIT);
  deepningStepBox->setValue(DEFAULT_NODE_DEEPNING_STEP);
  nodeLimitBox->setValue(DEFAULT_NODE_LIMIT);
  tableSizeLimitBox->setValue(DEFAULT_TABLE_SIZE_LIMIT);
  tableRecordLimitBox->setValue(DEFAULT_TABLE_RECORD_LIMIT);
  checkmateNodeLimitBox->setValue(DEFAULT_CHECKMATE_NODE_LIMIT);
  searchTimeBox->setValue(DEFAULT_TIME);
}

void SearchDialogImpl::resetValue()
{
  searchPlayerComboBox->setCurrentItem(algorithmIndex);
  depthLimitBox->setValue(depthLimit);
  initialDepthLimitBox->setValue(initialDepthLimit);
  deepningStepBox->setValue(deepningStep);
  nodeLimitBox->setValue(nodeLimit);
  tableSizeLimitBox->setValue(tableSizeLimit);
  tableRecordLimitBox->setValue(tableRecordLimit);
  checkmateNodeLimitBox->setValue(checkmateNodeLimit);
  searchTimeBox->setValue(searchTime);
}
