/* dualEvaluationDialog.cc
 */
#include "dualEvaluationDialog.h"

#include <qpainter.h>
#include <qpushbutton.h>
#include <qlayout.h>
#if QT_VERSION >= 0x040000
#include <QMouseEvent>
#endif

QRect DualEvaluationDialog::lastGeometry(100, 100, 640, 300);

class DualEvaluationGraph : public QWidget
{
public:
  DualEvaluationGraph(DualEvaluationDialog *parent, const char *name = 0);
  void setInfo(const osl::stl::vector<osl::record::SearchInfo>& info) {
    this->info = info;
  }
  void setCursor(int new_cursor) { 
    cursor = new_cursor; 
    update();
  }
protected:
  void paintEvent(QPaintEvent *);
  void mouseReleaseEvent(QMouseEvent *e);
private:
  int y(int value, int adjust=0) const
  {
    const int h = std::max(height(),1);
    return std::max(adjust, 
		    std::min(h-adjust, h/2 + adjust - value*h/8000));
  }
  int yvalue(size_t index, int adjust=0) const
  {
    return y(info.at(index).value, adjust);
  }
  int x(int index) const
  {
    return width()*index/(1+info.size());
  }
  int x2index(int x) const
  {
    return x*(1+info.size())/width();
  }
  osl::stl::vector<osl::record::SearchInfo> info;
  int cursor;
  DualEvaluationDialog *dialog;
};

DualEvaluationGraph::DualEvaluationGraph(DualEvaluationDialog *parent, 
					 const char *name)
  : QWidget(parent, name), cursor(0), dialog(parent)
{
}

void DualEvaluationGraph::mouseReleaseEvent(QMouseEvent *e)
{
  const int new_index = x2index(e->x());
  setCursor(new_index);
  dialog->emitSelected(new_index);
}

void DualEvaluationGraph::paintEvent(QPaintEvent *)
{
  QPixmap pixmap(width(), height());

  QPainter painter(&pixmap);
  QBrush brush(QColor("white"));
  painter.fillRect(0, 0, width(), height(), brush);
  painter.setPen(QColor("grey"));
  painter.drawLine(0, height()/4*1, width(), height()/4*1);
  painter.drawLine(0, height()/4*2, width(), height()/4*2);
  painter.drawLine(0, height()/4*3, width(), height()/4*3);

  painter.setPen(QColor("black"));
  painter.drawLine(x(cursor), 0, x(cursor), height());
  for (size_t i = 20; i < info.size(); i+=20)
  {
    painter.drawLine(x(i), height()/2-3, x(i), height()/2+3);
    painter.drawText(x(i), height()/2+20, QString("%1").arg(i));
  }
  painter.drawText(5, 20, QString::fromUtf8("先手優勢"));
  painter.drawText(5, height()-5, QString::fromUtf8("後手優勢"));
  painter.drawText(5, y(+2000), QString("+%1").arg(2000));
  painter.drawText(5, y(-2000), QString("-%1").arg(2000));

  painter.setPen(QColor("blue"));
  for (size_t i = 2; i < info.size(); i+=2)
  {
    painter.drawLine(x(i-2), yvalue(i-2),
		     x(i),   yvalue(i));
  }
  painter.setPen(QColor("red"));
  for (size_t i = 3; i < info.size(); i+=2)
  {
    painter.drawLine(x(i-2), yvalue(i-2, 1),
		     x(i),   yvalue(i, 1));
  }

  bitBlt(this, 0, 0, &pixmap, 0, 0, width(), height());
}

DualEvaluationDialog::
DualEvaluationDialog(QWidget *parent, const char *name)
  : QDialog(parent, name)
{
  QVBoxLayout *layout = new QVBoxLayout(this);
  graph = new DualEvaluationGraph(this);
  layout->addWidget(graph);

  QPushButton *button = new QPushButton(this);
  button->setText("&OK");
  layout->addWidget(button);
  connect(button, SIGNAL(clicked()), this, SLOT(accept()));
}

void DualEvaluationDialog::showEvent(QShowEvent *event)
{
  setGeometry(lastGeometry);
  if (geometry().width() < 200 || geometry().height() < 200)
    resize(std::max(geometry().width(), 200), 
	   std::max(geometry().height(),200));
  QDialog::showEvent(event);
}

void DualEvaluationDialog::hideEvent(QHideEvent *event)
{
  lastGeometry = geometry();
  QDialog::hideEvent(event);
}

void DualEvaluationDialog::
setInfo(const osl::stl::vector<osl::record::SearchInfo>& info)
{
  graph->setInfo(info);
}

void DualEvaluationDialog::setIndex(int index)
{
  graph->setCursor(index);
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
