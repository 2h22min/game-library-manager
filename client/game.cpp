#include "game.h"

#include <QJsonArray>

Game::Game() {}

Game::Game(QJsonObject data) {
    _id = data["_id"].toString();
    title = data["title"].toString();
    for (auto genre : data["genres"].toArray()) {
        genres.insert(genre.toString());
    }
    platform = Platform();
    platform.platform_id = data["platform_id"].toInt();
    platform.name = data["platform"].toString();
    notes = data["notes"].toString();
}
