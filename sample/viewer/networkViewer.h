#ifndef _NETWORK_VIEWER_H
#define _NETWORK_VIEWER_H
#include "boardAndListTabChild.h"
#include "moveTree.h"

class NetworkMoveItem;
class NetworkTip;

class NetworkMoveViewer : public MoveTree
{
  Q_OBJECT

 public:
  NetworkMoveViewer(QWidget *parent = 0, const char *name = 0);
  ~NetworkMoveViewer();

 public slots:
  
 private:
  NetworkTip *tip;
};

class NetworkViewer : public BoardAndListTabChild
{
  Q_OBJECT
  QWidget* networkClient;

 public:
  NetworkViewer(QWidget *parent = 0, const char *name = 0);

 private slots:
  void receive_board(QString);
  void send_board();

 signals:
  void sendBoard(gpsshogi::gui::Board *);
};
#endif // _NETWORK_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
