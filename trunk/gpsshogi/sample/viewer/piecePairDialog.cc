#include "piecePairDialog.h"
#include "piecePair.h"

#include <qlayout.h>
#include <qpushbutton.h>
#include <qlabel.h>

PiecePairDialog::PiecePairDialog(const osl::state::SimpleState &state,
				 QWidget *parent, const char *name)
  : QDialog(parent, name)
{
  PiecePair *pair = new PiecePair(state, PiecePair::OPENING, this);
  PiecePair *endPair = new PiecePair(state, PiecePair::ENDING, this);
  PiecePair *progressPair = new PiecePair(state, PiecePair::PROGRESS, this);
  QVBoxLayout *openingLayout = new QVBoxLayout;
  openingLayout->addWidget(new QLabel("Opening", this));
  openingLayout->addWidget(pair);
  QVBoxLayout *endingLayout = new QVBoxLayout;
  endingLayout->addWidget(new QLabel("Ending", this));
  endingLayout->addWidget(endPair);
  QVBoxLayout *progressLayout = new QVBoxLayout;
  progressLayout->addWidget(new QLabel("Progress", this));
  progressLayout->addWidget(progressPair);
  
  QHBoxLayout *layout = new QHBoxLayout;
  layout->addLayout(openingLayout);
  layout->addLayout(endingLayout);
  layout->addLayout(progressLayout);
  QVBoxLayout *mainLayout = new QVBoxLayout(this);
  mainLayout->addLayout(layout);
  QPushButton *button = new QPushButton(this);
  button->setText("&OK");
  mainLayout->addWidget(button);
  connect(button, SIGNAL(clicked()), this, SLOT(accept()));
  resize(mainLayout->sizeHint());
}
