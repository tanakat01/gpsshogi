#include "searchdialogimpl.h"

#include <qcombobox.h>

SearchDialogImpl::SearchDialogImpl(const QStrList *list,
				   QWidget *parent, const char *name)
  : SearchDialog(parent, name)
{
  searchPlayerComboBox->insertStrList(list);
}
