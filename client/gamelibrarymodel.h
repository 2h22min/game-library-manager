#ifndef GAMELIBRARYMODEL_H
#define GAMELIBRARYMODEL_H

#include "game.h"

#include <QStandardItemModel>


class GameLibraryModel : public QStandardItemModel
{
public:
    GameLibraryModel(QObject *parent);
    void appendGameRow(Game *game);
};

#endif // GAMELIBRARYMODEL_H
