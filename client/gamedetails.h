#ifndef GAMEDETAILS_H
#define GAMEDETAILS_H

#include "game.h"
#include <QWidget>

class GameDetails : public QWidget
{
    Q_OBJECT
public:
    explicit GameDetails(Game *game = new Game, QWidget *parent = nullptr);

signals:
};

#endif // GAMEDETAILS_H
