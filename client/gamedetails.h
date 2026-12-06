#ifndef GAMEDETAILS_H
#define GAMEDETAILS_H

#include "game.h"
#include <QComboBox>
#include <QLineEdit>
#include <QStringListModel>
#include <QTextEdit>
#include <QWidget>

class GameDetails : public QWidget
{
    Q_OBJECT
public:
    explicit GameDetails(QWidget *parent = nullptr);
    void setGame(Game *game);
    void resetForm();

    Game *game;
    QLineEdit *gameTitle;
    QComboBox *platformBox;
    QStringListModel *genresModel;
    QStringList savedPlatforms;
    QStringList savedGenres;
    QStringList currentGenres;
    QLineEdit *genreInput;
    QTextEdit *description;
    QTextEdit *notes;
signals:
    void savedDetails();
    void backClicked();
};

#endif // GAMEDETAILS_H
