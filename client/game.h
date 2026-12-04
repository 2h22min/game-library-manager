#ifndef GAME_H
#define GAME_H

#include "platform.h"

#include <QJsonObject>
#include <QString>
#include <set>


class Game
{
public:
    Game();
    Game(QJsonObject);
    QString _id;
    QString title;
    Platform platform;
    QString description;
    std::set<QString> genres;
    int release_year;
    std::set<int> developer_id;
    QString notes;
};

#endif // GAME_H
