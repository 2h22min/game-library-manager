#ifndef PLATFORM_H
#define PLATFORM_H

#include <QString>
#include <QJsonObject>


class Platform
{
public:
    Platform();
    QJsonObject toJSON() const;

    int platform_id;
    QString name;
    QString URL;
    QString notes;
};

#endif // PLATFORM_H
