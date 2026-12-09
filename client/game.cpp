#include "game.h"

#include <QJsonArray>

Game::Game() {}

Game::Game(QJsonObject data) {
    _id = data["_id"].toString();
    reloadFromJSON(data);
}

void Game::reloadFromJSON(QJsonObject data) {
    title = data["title"].toString();
    description = data["description"].toString();
    for (auto genre : data["genres"].toArray()) {
        if (!genres.contains(genre.toString()))
            genres.append(genre.toString());
    }
    release_year = data["release_year"].toInt();
    notes = data["notes"].toString();

    auto platformData = data["platform"].toObject();
    platform = Platform();
    platform.platform_id = data["platform_id"].toInt();
    platform.name = platformData["name"].toString();
    platform.URL = platformData["URL"].toString();
    platform.notes = platformData["notes"].toString();
}

QJsonObject Game::toJSON() const {
    auto obj = QJsonObject();
    obj.insert("_id", _id);
    obj.insert("title", title);
    obj.insert("platform_id", platform.platform_id);
    obj.insert("description", description);
    auto genresArr = QJsonArray::fromStringList(genres);
    obj.insert("genres", genresArr);
    obj.insert("release_year", release_year);
    obj.insert("notes", notes);
    return obj;
}

QByteArray Game::toReqData() {    // valid data for put/post request to send API
    auto obj = toJSON();
    obj.remove("release_year");    // ineditable by user
    if (obj["description"].toString().isEmpty())
        obj.remove("description");
    if (obj["notes"].toString().isEmpty())
        obj.remove("notes");
    QJsonDocument doc(obj);
    return doc.toJson();
}
