#include "piecePairDialog.h"
#include "piecePair.h"

#include <qscrollview.h>
#include <qlayout.h>
#include <qpushbutton.h>
#include <qlabel.h>

class PiecePairView : public QWidget
{
public:
  PiecePairView(const osl::state::SimpleState &state,
		QWidget *parent = 0, const char *name = 0)
    : QWidget(parent, name) {
    PiecePair *pair = new PiecePair(state, PiecePair::OPENING, this);
    PiecePair *endPair = new PiecePair(state, PiecePair::ENDING, this);
    PiecePair *progressPair = new PiecePair(state, PiecePair::PROGRESS, this);
    openingLayout = new QVBoxLayout;
    openingLayout->addWidget(new QLabel("Opening", this));
    openingLayout->addWidget(pair);
    endingLayout = new QVBoxLayout;
    endingLayout->addWidget(new QLabel("Ending", this));
    endingLayout->addWidget(endPair);
    progressLayout = new QVBoxLayout;
    progressLayout->addWidget(new QLabel("Progress", this));
    progressLayout->addWidget(progressPair);
  
    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->addLayout(openingLayout);
    layout->addLayout(endingLayout);
    layout->addLayout(progressLayout);
  }

  QSize minimumSizeHint() const {
    return QSize(openingLayout->sizeHint().width()
		 + endingLayout->sizeHint().width(),
		 progressLayout->sizeHint().height());
  }
private:
  QVBoxLayout *openingLayout, *endingLayout, *progressLayout;
};

PiecePairDialog::PiecePairDialog(const osl::state::SimpleState &state,
				 QWidget *parent, const char *name)
  : QDialog(parent, name)
{
  QScrollView *sv = new QScrollView(this);
  PiecePairView *view = new PiecePairView(state, sv->viewport());
  sv->addChild(view);
  QVBoxLayout *mainLayout = new QVBoxLayout(this);
  mainLayout->addWidget(sv);
  QPushButton *button = new QPushButton(this);
  button->setText("&OK");
  mainLayout->addWidget(button);
  connect(button, SIGNAL(clicked()), this, SLOT(accept()));
  resize(view->minimumSizeHint());
}
