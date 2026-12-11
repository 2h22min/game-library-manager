#include "mainwindow.h"

#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStatusBar>
#include <QMessageBox>
#include <QFileDialog>
#include <QJsonArray>
#include <QPushButton>
#include <QStandardPaths>

bool MainWindow::saveFile(const QString &path)
{
    // QSaveFile writes into a temporary file and replaces the real one only in commit().
    // A crash or a full disk in the middle of saving can't destroy the old file.
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Save", QString("Cannot write %1:\n%2").arg(path, file.errorString()));
        return false;
    }

    auto libraryArray = QJsonArray();
    for (const Game &value : std::as_const(model->games)) // only values (not hash keys)
    {
        auto gameObject = value.toJSON();
        gameObject["platform"] = model->getPlatform(value.platform.platform_id).toJSON();
        libraryArray.append(gameObject);
    }
    QJsonDocument document = QJsonDocument(libraryArray);
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << document.toJson(QJsonDocument::Compact);
    out.flush();

    if (!file.commit()) {                   // THIS is the moment the file really changes
        QMessageBox::warning(this, "Save", QString("Cannot save %1:\n%2").arg(path, file.errorString()));
        return false;
    }

    setCurrentFile(path);
    statusBar()->showMessage("Saved", 2000);
    return true;
}

bool MainWindow::openFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Open", QString("Cannot open %1:\n%2").arg(path, file.errorString()));
        return false;
    }

    QByteArray json = file.readAll();
    loadJSONGames(json);

    setCurrentFile(path);
    return true;
}

void MainWindow::setCurrentFile(const QString &path)
{
    m_path = path;
}

QString MainWindow::getDefaultFile()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);     // create the folder (and parents) if missing
    const QString path = QDir(dir).filePath("tasks.json");   // joins with the right separator
    return path;
}

bool MainWindow::maybeSave()
{
    if (model->rowCount() == 0)
        return true;    // nothing to lose

    const auto answer = QMessageBox::question(
        this, "MainWindow", "Save your library?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);

    if (answer == QMessageBox::Save)
        return saveAs();    // false if the user cancels or saving fails
    if (answer == QMessageBox::Cancel)
        return false;
    return true;    // Discard
}

void MainWindow::newFile()
{
    if (!maybeSave())
        return;
    // m_editor->clear();
    setCurrentFile(QString());
}

void MainWindow::open()
{
    if (!maybeSave())
        return;
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Open"), QString(), "(*.json)");
    if (!path.isEmpty())
        openFile(path);
}

bool MainWindow::save()
{
    return saveAs();
}

bool MainWindow::saveAs()
{
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Save library as JSON"), m_path, "(*.json)");
    if (path.isEmpty())
        return false;   // Cancel
    return saveFile(path);
}

void MainWindow::load()
{
    if (!maybeSave())
        return;
    loadCloud();
}

void MainWindow::loadCloud() {
    dataBuffer.clear();
    QNetworkRequest req{QUrl(QString("http://localhost:3000/games/basic"))};
    netReply = netManager->get(req);
    connect(netReply, &QNetworkReply::readyRead, this, &MainWindow::readData);
    connect(netReply, &QNetworkReply::finished, this, &MainWindow::finishReading);
}

bool MainWindow::saveCloud() { return true; }   // TODO

void MainWindow::saveGameCloud() {
    dataBuffer.clear();
    QNetworkRequest req_game{
        QUrl(QString("http://localhost:3000/games/%1").arg(savingGame._id))};
    req_game.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    netReply = netManager->put(req_game, savingGame.toReqData());
    connect(netReply, &QNetworkReply::readyRead, this, &MainWindow::readData);
    connect(netReply, &QNetworkReply::finished, this, &MainWindow::finishReadingGameEdit);
}

void MainWindow::savePlatform() {
    dataBuffer.clear();
    QNetworkRequest req{QUrl(QString("http://localhost:3000/platforms/%1"
                                     ).arg(savingGame.platform.platform_id))};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    netReply = netManager->put(req, savingGame.platform.toReqData());
    connect(netReply, &QNetworkReply::readyRead, this, &MainWindow::readData);
    connect(netReply, &QNetworkReply::finished, this, &MainWindow::finishReadingPlatformEdit);
}

void MainWindow::readData()
{
    dataBuffer.append(netReply->readAll());
}

void MainWindow::showNetworkErrorBox()
{
    qDebug() << "Network error: " << netReply->errorString();
    QMessageBox msgBox(this);
    msgBox.setIcon(QMessageBox::Warning);
    msgBox.setWindowTitle("Network error");
    msgBox.setText(QString("Request[Error] : %1").arg(netReply->errorString()));
    msgBox.setInformativeText("Is the server configured and running?");
    QPushButton *offlineButton = msgBox.addButton(tr("Switch to offline mode"), QMessageBox::AcceptRole);
    msgBox.setDefaultButton(offlineButton);
    msgBox.exec();
    if (msgBox.clickedButton() == offlineButton) {
        setOfflineMode(true);
    }
}

void MainWindow::finishReading()
{
    if (netReply->error() != QNetworkReply::NoError) {
        showNetworkErrorBox();
    } else {
        loadJSONGames(dataBuffer);
    }
}

void MainWindow::finishReadingDetails()
{
    if (netReply->error() != QNetworkReply::NoError) {
        showNetworkErrorBox();
    } else {
        QJsonParseError parseErr;
        QJsonObject gameData = QJsonDocument::fromJson(dataBuffer, &parseErr).object();
        auto game = model->getGame(gameData["_id"].toString());
        game.reloadFromJSON(gameData);
        cachePlatform(game.platform);
        details->setGame(game);
    }
}

void MainWindow::finishReadingGameEdit()
{
    bool isMissingFromDB = false;
    if (netReply->attribute(QNetworkRequest::
                            HttpStatusCodeAttribute).toInt() == 404) {
        isMissingFromDB = true;
    } else {
        QJsonObject responseData = QJsonDocument::fromJson(dataBuffer).object();
        if (responseData.value("error") == "Invalid _id") {
            isMissingFromDB = true;
        } else if (netReply->error() != QNetworkReply::NoError) {
            showNetworkErrorBox();
        }
    }
    // next network request
    if (isMissingFromDB) {
        dataBuffer.clear();
        QNetworkRequest req_game{QUrl(QString("http://localhost:3000/games"))};
        req_game.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
        netReply = netManager->post(req_game, savingGame.toReqData());    // add game instead
        connect(netReply, &QNetworkReply::readyRead, this, &MainWindow::readData);
        connect(netReply, &QNetworkReply::finished, this, &MainWindow::finishReadingGameAdd);
    } else if (!savingGame.platform.name.isEmpty())
        savePlatform(); // send /platforms request(s) after /games reply
    else
        openHome(); // reload table from updated database
}

void MainWindow::finishReadingGameAdd()
{
    if (netReply->error() != QNetworkReply::NoError) {
        showNetworkErrorBox();
    }
    // next network request
    if (!savingGame.platform.name.isEmpty())
        savePlatform(); // send /platforms request(s) after /games reply
    else
        openHome(); // reload table from updated database
}

void MainWindow::finishReadingPlatformEdit()
{
    bool isMissingFromDB = false;
    if (netReply->attribute(QNetworkRequest::
                            HttpStatusCodeAttribute).toInt() == 404) {
        isMissingFromDB = true;
    } else if (netReply->error() != QNetworkReply::NoError) {
        showNetworkErrorBox();
    }
    // next network request
    if (isMissingFromDB) {
        dataBuffer.clear();
        QNetworkRequest req{
            QUrl(QString("http://localhost:3000/platforms"))};
        req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
        netReply = netManager->post(req, savingGame.platform.toReqData());
        connect(netReply, &QNetworkReply::readyRead, this, &MainWindow::readData);
        connect(netReply, &QNetworkReply::finished, this, [this]() {
            if (netReply->error() != QNetworkReply::NoError) {
                showNetworkErrorBox();
            }
            openHome();
        });
    } else {
        openHome();
    }
}

void MainWindow::loadJSONGames(QByteArray &json)
{
    model->removeRows(0, model->rowCount());

    //CONVERT THE DATA FROM A JSON DOC TO A JSON ARRAY
    QJsonParseError parseErr;
    QJsonArray gamesInfo = QJsonDocument::fromJson(json, &parseErr).array();

    for (auto gameDataRef : gamesInfo) {
        QJsonObject gameData = gameDataRef.toObject();  // convert JsonValueRef
        Game *game = new Game(gameData);
        model->appendGameRow(game);
        if (!model->platforms.contains(game->platform.platform_id))
            cachePlatform(game->platform);  // basic details first time
    }
}

void MainWindow::loadGameDetails(QString _id)
{
    dataBuffer.clear();
    QNetworkRequest req{QUrl(QString("http://localhost:3000/games/full/%1").arg(_id))};
    netReply = netManager->get(req);
    connect(netReply, &QNetworkReply::readyRead, this, &MainWindow::readData);
    connect(netReply, &QNetworkReply::finished, this, &MainWindow::finishReadingDetails);
}

void MainWindow::saveDetails()
{
    savingGame = details->game;

    if (!savingGame.platform.name.isEmpty()) {
        auto oldPlatform = model->getPlatform(savingGame.platform.platform_id);
        if (!model->platforms.contains(savingGame.platform.platform_id)
            || oldPlatform.name != savingGame.platform.name) {
            savingGame.platform.platform_id = model->platforms.count();
        }
        cachePlatform(savingGame.platform);
    }

    if (savingGame._id.isEmpty())
        savingGame._id = QString("%1").arg(model->games.count());

    if (offline) {
        model->games.insert(savingGame._id, savingGame);
        saveFile(m_path);
        openHome(); // reload all games after save
    } else saveGameCloud(); // synchronize cloud database
}

void MainWindow::deleteGame(QString _id)
{
    if (offline) {
        model->games.remove(_id);
        saveFile(m_path);
        openHome();
    } else {
        dataBuffer.clear();
        QNetworkRequest req_game{
            QUrl(QString("http://localhost:3000/games/%1").arg(_id))};
        req_game.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
        netReply = netManager->deleteResource(req_game);
        connect(netReply, &QNetworkReply::readyRead, this, &MainWindow::readData);
        connect(netReply, &QNetworkReply::finished, this, &MainWindow::finishReadingGameAdd);
    }
}

void MainWindow::search(QString query) {
    dataBuffer.clear();
    QNetworkRequest req{QUrl(QString(
        "http://localhost:3000/games/search?query=%1").arg(query))};
    netReply = netManager->get(req);
    connect(netReply, &QNetworkReply::readyRead, this, &MainWindow::readData);
    connect(netReply, &QNetworkReply::finished, this, [this](){
        finishReading();
        statusBar()->showMessage(
            QString("%1 results found").arg(model->rowCount()), 5000);
    });
}

void MainWindow::gamesByPlatform(int id) {
    dataBuffer.clear();
    QNetworkRequest req{QUrl(QString(
        "http://localhost:3000/platforms/%1/games").arg(id))};
    netReply = netManager->get(req);
    connect(netReply, &QNetworkReply::readyRead, this, &MainWindow::readData);
    connect(netReply, &QNetworkReply::finished, this, [this](){
        auto gamesBytes = dataBuffer;
        if (netReply->attribute(QNetworkRequest::
                                HttpStatusCodeAttribute).toInt() == 404) {
            QJsonArray emptyArray;
            QJsonDocument doc(emptyArray);
            gamesBytes = doc.toJson();
        } else if (netReply->error() != QNetworkReply::NoError) {
            showNetworkErrorBox();
            return;
        }
        loadJSONGames(gamesBytes);
        statusBar()->showMessage(
            QString("%1 results found").arg(model->rowCount()), 5000);
    });
}
