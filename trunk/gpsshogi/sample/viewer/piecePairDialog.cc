#include "piecePairDialog.h"
#include "piecePair.h"

#include <qlayout.h>
#include <qpushbutton.h>

PiecePairDialog::PiecePairDialog(const osl::state::SimpleState &state,
				 QWidget *parent, const char *name)
  : QDialog(parent, name)
{
  PiecePair *pair = new PiecePair(state, this);
  
  QVBoxLayout *layout = new QVBoxLayout(this);
  layout->addWidget(pair);
  QPushButton *button = new QPushButton(this);
  button->setText("&OK");
  layout->addWidget(button);
  connect(button, SIGNAL(clicked()), this, SLOT(accept()));
  resize(layout->sizeHint());
}
