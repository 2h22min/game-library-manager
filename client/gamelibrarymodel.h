#ifndef GAMELIBRARYMODEL_H
#define GAMELIBRARYMODEL_H

#include "game.h"

#include <QString>
#include <QStandardItemModel>


class GameLibraryModel : public QStandardItemModel
{
public:
    GameLibraryModel(QObject *parent);
    void appendGameRow(Game *game);
    Game* getGame(QString _id);

    QHash<QString, Game*> games;
};

#endif // GAMELIBRARYMODEL_H
