#ifndef GAME_H
#define GAME_H

#include "platform.h"

#include <QObject>
#include <QJsonObject>

class Game : public QObject
{
    Q_OBJECT
public:
    explicit Game(QObject *parent = nullptr);
    Game(QJsonObject data, QObject *parent = nullptr);
    QJsonObject toJSON();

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
