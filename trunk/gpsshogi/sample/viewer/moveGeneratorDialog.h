#ifndef _MOVE_GENERATOR_DIALOG_H
#define _MOVE_GENERATOR_DIALOG_H
#include <qdialog.h>
#include "osl/state/simpleState.h"
#include "osl/stl/vector.h"

class MoveGeneratorDialog : public QDialog
{
public:
  MoveGeneratorDialog(const osl::state::SimpleState &state,
		      const osl::stl::vector<osl::Move> &moves,
		      int limit,
		      QWidget *parent = 0, const char *name = 0);
};

#endif // _MOVE_GENERATOR_DIALOG_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
