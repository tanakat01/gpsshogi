#ifndef _NETWORK_VIEWER_H
#define _NETWORK_VIEWER_H
#include "boardAndListTabChild.h"
#include "moveTree.h"
#include "network/networkClient.h"

class NetworkMoveItem;
class NetworkTip;

class NetworkMoveViewer : public MoveTree
{
  Q_OBJECT

 public:
  NetworkMoveViewer(QWidget *parent = 0, const char *name = 0);
  ~NetworkMoveViewer();
  void add(const osl::Move& move);
  void clear();

 public slots:
  
 private:
  NetworkTip *tip;
  NetworkMoveItem *last_move;
};

class NetworkViewer : public BoardAndListTabChild
{
  Q_OBJECT
  NetworkClient* networkClient;

 public:
  NetworkViewer(QWidget *parent = 0, const char *name = 0);

 public slots:
  void setHostname(QString);
  void setUsername(QString);
  void setPassword(QString);
  void connect();

 private slots:
  void receive_board(QString);
  void receive_last_move(QString);

};
#endif // _NETWORK_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
