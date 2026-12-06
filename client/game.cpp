#include "game.h"

#include <QJsonArray>

Game::Game(QObject *parent) : QObject{parent} {}

Game::Game(QJsonObject data, QObject *parent) : QObject(parent) {
    _id = data["_id"].toString();
    title = data["title"].toString();
    for (auto genre : data["genres"].toArray()) {
        if (!genres.contains(genre.toString()))
            genres.append(genre.toString());
    }
    platform = Platform();
    platform.platform_id = data["platform_id"].toInt();
    platform.name = data["platform"].toString();
    description = data["description"].toString();
    release_year = data["release_year"].toInt();
    notes = data["notes"].toString();
}

QJsonObject Game::toJSON() {
    auto obj = QJsonObject();
    obj.insert("_id", _id);
    obj.insert("title", title);
    obj.insert("platform_id", platform.platform_id);
    // TODO: nested platform object
    // auto platformObj = QJsonObject();
    // platformObj.insert("platform_id", platform.platform_id);
    obj.insert("platform", platform.name);
    obj.insert("description", description);
    auto genresArr = QJsonArray::fromStringList(genres);
    obj.insert("genres", genresArr);
    obj.insert("release_year", release_year);
    obj.insert("notes", notes);
    return obj;
}
