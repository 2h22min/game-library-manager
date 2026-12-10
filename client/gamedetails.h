#ifndef GAMEDETAILS_H
#define GAMEDETAILS_H

#include "game.h"
#include <QComboBox>
#include <QDataWidgetMapper>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QStringListModel>
#include <QTextEdit>
#include <QWidget>

class GameDetails : public QWidget
{
    Q_OBJECT
public:
    explicit GameDetails(QWidget *parent = nullptr);
    void setGame(Game game);
    void resetForm();
    void loadPlatform(Platform platform);

    Game game;
    QLineEdit *gameTitle;
    QComboBox *platformBox;
    QSpinBox *platformID;
    QLineEdit *platformNotes;
    QLineEdit *platformURL;
    QDataWidgetMapper *platformsMapper;
    QStandardItemModel *platformsModel;
    QStringListModel *genresModel;
    QStringList savedPlatforms;
    QStringList savedGenres;
    QStringList currentGenres;
    QLineEdit *genreInput;
    QTextEdit *description;
    QTextEdit *notes;
    QPushButton *removeButton;

signals:
    void savedDetails();
    void backClicked();
    void removeClicked();
private slots:
    void setMapperIndexFromName(QString name);
};

#endif // GAMEDETAILS_H
