#ifndef GAME_H
#define GAME_H

#include "platform.h"

#include <QString>
#include <set>


class Game
{
public:
    Game();
    QString title;
    Platform platform;
    QString description;
    std::set<QString> genres;
    int release_year;
    std::set<int> developer_id;
    QString notes;
};

#endif // GAME_H
