#ifndef GAME_H
#define GAME_H

#include "platform.h"

class Game
{
public:
    Game();
    Game(QJsonObject data);
    void reloadFromJSON(QJsonObject data);
    QJsonObject toJSON() const;
    QByteArray toReqData();

    QString _id;
    QString title;
    Platform platform;
    QString description;
    QStringList genres;
    int release_year;
    std::set<int> developer_id;
    QString notes;
};

#endif // GAME_H
