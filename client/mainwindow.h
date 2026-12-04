#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "game.h"
#include "gamelibrarymodel.h"
#include "platform.h"

#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    // void onGameActivated(Game game);
    void readData();
    void finishReading();
private:
    QWidget *central;
    GameLibraryModel *model;
    QNetworkAccessManager *netManager;  // to send and receive network messages
    QNetworkReply *netReply;    // response from API to sent QNetworkRequest
    QByteArray dataBuffer;  // to contain the data received from the API
    QWidget *setTableView();
};


#endif // MAINWINDOW_H
