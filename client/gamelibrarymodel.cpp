#include "gamelibrarymodel.h"

GameLibraryModel::GameLibraryModel(QObject *parent) : QStandardItemModel(0, 4, parent) {
    setHorizontalHeaderLabels({"Title", "Platform", "Genres", "Notes"});
}

void GameLibraryModel::appendGameRow(Game *game) {
    auto game_id = game->_id;
    games.insert(game_id, game);

    auto *gameTitle = new QStandardItem(game->title);
    gameTitle->setData(game_id, Qt::UserRole);
    gameTitle->setEditable(false);

    auto *platformName = new QStandardItem(game->platform.name);
    platformName->setData(game_id, Qt::UserRole);
    platformName->setTextAlignment(Qt::AlignCenter);
    platformName->setEditable(false);

    QString genresList;
    for (const QString &genre : game->genres) {
        if (!genresList.isEmpty()) {
            genresList.append(", ");
        }
        genresList.append(genre);
    }
    auto *genres = new QStandardItem(genresList);
    genres->setData(game_id, Qt::UserRole);
    genres->setEditable(false);

    auto *notes = new QStandardItem(game->notes);
    notes->setData(game_id, Qt::UserRole);
    notes->setEditable(false); // TODO: editable from view with persistence

    appendRow({gameTitle, platformName, genres, notes});
}

Game* GameLibraryModel::getGame(QString _id) {
    return games.value(_id);
}
