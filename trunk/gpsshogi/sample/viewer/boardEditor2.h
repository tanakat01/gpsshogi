#ifndef _BOARDEDITOR2_H
#define _BOARDEDITOR2_H
#include "tabchild.h"

namespace gpsshogi
{
  namespace gui
  {
    class EditBoard2;
  }
}

class QLineEdit;

class BoardEditor2 : public TabChild
{
  Q_OBJECT
public:
  BoardEditor2(QWidget *parent = 0);
  virtual void forward() {
  }
  virtual void backward() {
  }
  virtual void toInitialState() {
  }
  virtual void toLastState() {
  }
  virtual int moveCount() const {
    return 0;
  }
  virtual osl::Player turn() const {
    return osl::BLACK;
  }
  virtual const osl::state::SimpleState& getState();
  virtual void toggleOrientation() {
  }
  virtual osl::state::SimpleState getStateAndMovesToCurrent(osl::stl::vector<osl::Move> &/*moves*/) {
    return state;
  }
  virtual QWidget *moveGenerateDialog() {
    return NULL;
  }
  void setState(const osl::state::SimpleState &state);
private slots:
  void processText();
  void reserveToBlack();
  void reserveToWhite();
private:
  osl::state::SimpleState state;
  osl::Player player;
  gpsshogi::gui::EditBoard2 *board;
  QLineEdit *line_edit;
};
#endif // _BOARDEDITOR2_H
