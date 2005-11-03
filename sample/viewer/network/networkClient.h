#ifndef _NETWORK_CLIENT_H
#define _NETWORK_CLIENT_H
#include <qsocket.h>
#include <qapplication.h>
#include <qvbox.h>
#include <qtextedit.h>
#include <qlineedit.h>
#include <qlabel.h>
#include <qpushbutton.h>
#include <qcombobox.h>
#include <qstringlist.h>
#include <qtextstream.h>
#include <qregexp.h>

class NetworkClient : public QVBox
{
  Q_OBJECT

 public:
  NetworkClient(QWidget *parent);

 public slots:
  void setHostname(QString);
  void setUsername(QString);
  void setPassword(QString);
  void openConnection();
  void closeConnection();
  void toggleConnection();
  void updateList();
  void show(QString);

 signals:
  void gotWho(QString);
  void gotGames(QString);
  void gotBoard(QString);

 private slots:
  void socketReadyRead();
  void socketConnected();
  void socketConnectionClosed();
  void socketClosed();
  void socketError(int e);

  void send_chat();
  void show_game();
  void show_message(QString);
  void update_who(QString);
  void update_games(QString);

private:
  bool connected, retr_who, retr_games, retr_board;

  void handle_command(QString com, QString arg);

  QSocket *socket;
  QString who_str, games_str, board_str;
  QComboBox *who, *games;
  QTextEdit *info_text;
  QLineEdit *input;
  QLineEdit *hostname, *username, *password;
  QPushButton *toggle;
  QRegExp chat_re, command_re, who_re;
};

#endif // _NETWORK_CLIENT_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
