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
    Game getGame(QString _id);
    Platform getPlatform(int platform_id);

    QHash<QString, Game> games;
    QHash<int, Platform> platforms;
    QSet<QString> genres;
};

#endif // GAMELIBRARYMODEL_H
