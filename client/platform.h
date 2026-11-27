#ifndef PLATFORM_H
#define PLATFORM_H

#include <QString>


class Platform
{
public:
    Platform();
    int platform_id;
    QString name;
    QString URL;
    QString notes;
};

#endif // PLATFORM_H
