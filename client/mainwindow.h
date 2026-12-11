#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "game.h"
#include "gamedetails.h"
#include "gamelibrarymodel.h"
#include "platform.h"

#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStackedWidget>
#include <QDataWidgetMapper>
#include <QCloseEvent>
#include <QPushButton>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void cachePlatform(Platform platform);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void openHome();
    void openDetails(QModelIndex index);
    void readData();
    void finishReading();
    void finishReadingDetails();
    void finishReadingGameEdit();
    void finishReadingGameAdd();
    void finishReadingPlatformEdit();
    void newFile();
    void open();
    bool saveAs();
    void load();
    bool saveCloud();
    void setOfflineMode(bool checked);
    void search(QString query);
    void gamesByPlatform(int id);
private:
    QWidget *setTableView();
    void loadCloud();
    void saveGameCloud();
    void savePlatform();
    void loadJSONGames(QByteArray &json);
    void loadGameDetails(QString _id);
    void saveDetails();
    void deleteGame(QString _id);
    void showNetworkErrorBox();
    bool maybeSave();
    void setCurrentFile(const QString &path);
    QString getDefaultFile();
    bool openFile(const QString &path);
    bool saveFile(const QString &path);
    bool save();
    void loadSettings();
    void saveSettings();
    void showAbout();

    QStackedWidget *central;
    QWidget *home;
    GameDetails *details;
    GameLibraryModel *model;
    QDataWidgetMapper *modelMapper;
    Game savingGame;
    QNetworkAccessManager *netManager;  // to send and receive network messages
    QNetworkReply *netReply;    // response from API to sent QNetworkRequest
    QByteArray dataBuffer;  // to contain the data received from the API
    bool offline = true;
    QAction *offlineAction;
    QAction *loadCloudAction;
    QAction *saveCloudAction;
    QString m_path;
    QLineEdit *searchBar;
    QPushButton *searchButton;
    QPushButton *backButton;
};


#endif // MAINWINDOW_H
