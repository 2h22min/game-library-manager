#include "platform.h"

Platform::Platform() {}

QJsonObject Platform::toJSON() const
{
    auto obj = QJsonObject();
    obj.insert("platform_id", platform_id);
    obj.insert("name", name);
    obj.insert("URL", URL);
    obj.insert("notes", notes);
    return obj;
}

QByteArray Platform::toReqData() {    // valid data for put/post request to send API
    auto obj = toJSON();
    if (obj["URL"].toString().isEmpty())
        obj.remove("URL");
    if (obj["notes"].toString().isEmpty())
        obj.remove("notes");
    QJsonDocument doc(obj);
    return doc.toJson();
}
