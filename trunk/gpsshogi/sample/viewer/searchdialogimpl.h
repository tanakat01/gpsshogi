#ifndef _SEARCH_DIALOG_IMPL_H
#define _SEARCH_DIALOG_IMPL_H
#include "searchdialog.h"

class SearchDialogImpl : public SearchDialog
{
public:
  SearchDialogImpl(const QStrList *list, QWidget *parent = 0, const char *name = 0);
};

#endif // _SEARCH_DIALOG_IMPL_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
