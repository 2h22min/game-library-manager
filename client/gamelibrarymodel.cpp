#include "gamelibrarymodel.h"

#include <QString>

GameLibraryModel::GameLibraryModel(QObject *parent) : QStandardItemModel(0, 4, parent) {
    setHorizontalHeaderLabels({"Title", "Platform", "Genres", "Notes"});
}

void GameLibraryModel::appendGameRow(Game *game) {
    auto *gameTitle = new QStandardItem(game->title);
    auto *platformName = new QStandardItem(game->platform.name);
    platformName->setTextAlignment(Qt::AlignCenter);
    QString genresList;
    for (const QString &genre : game->genres) {
        if (!genresList.isEmpty()) {
            genresList.append(", ");
        }
        genresList.append(genre);
    }
    auto *genres = new QStandardItem(genresList);
    auto *notes = new QStandardItem(game->notes);
    appendRow({gameTitle, platformName, genres, notes});
}
