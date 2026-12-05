#include "gamedetails.h"

#include <QComboBox>
#include <QCompleter>
#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPushButton>
#include <QSpinBox>
#include <QStringListModel>
#include <QTextEdit>

GameDetails::GameDetails(Game *game, QWidget *parent)
    : QWidget{parent}
{
    auto *gameTitle = new QLineEdit(this);
    gameTitle->setPlaceholderText("Game title");
    gameTitle->setText(game->title);

    auto *platformBox = new QComboBox(this);
    if (game->platform.name.isEmpty()) {
        QStringList platformExamples = {"Steam", "Epic Games", "PlayStation", "Nintendo Switch"};
        QStringList savedPlatforms;
        for (const QString &platformName : platformExamples) {
            savedPlatforms << platformName;
        }

        QCompleter *platformCompleter = new QCompleter(savedPlatforms, this);
        platformCompleter->setCaseSensitivity(Qt::CaseInsensitive);
        platformCompleter->setCompletionMode(QCompleter::InlineCompletion);
        platformCompleter->setFilterMode(Qt::MatchContains);

        platformBox->addItems(platformExamples);
        platformBox->setEditable(true);
        platformBox->setCompleter(platformCompleter);
    } else {
        platformBox->addItem(game->platform.name);
        platformBox->setDisabled(true);
    }

    auto *genresModel = new QStringListModel(this);
    genresModel->setStringList(game->genres);

    auto *genresView = new QListView(this);
    genresView->setModel(genresModel);

    QStringList genreExamples = {"Puzzle", "FPS", "Roguelike", "3D Platformer"};
    QStringList savedGenres;
    for (const QString &genreName : genreExamples) {
        savedGenres << genreName;
    }

    QCompleter *genreCompleter = new QCompleter(savedGenres, this);
    genreCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    genreCompleter->setFilterMode(Qt::MatchContains);

    auto *genreInput = new QLineEdit(this);
    genreInput->setPlaceholderText("e.g. Puzzle, FPS");
    genreInput->setCompleter(genreCompleter);

    auto *addGenreButton = new QPushButton("Add", this);
    auto *removeGenreButton = new QPushButton("Remove selected", this);
    QObject::connect(addGenreButton, &QPushButton::clicked, game,
        [game, genresModel, genreInput]() {
            QString newGenre = genreInput->text();
            if (newGenre.isEmpty())
                return;
            if (!game->genres.contains(newGenre, Qt::CaseInsensitive))
                game->genres.append(newGenre);
            genresModel->setStringList(game->genres);
            genreInput->clear();
    });
    QObject::connect(removeGenreButton, &QPushButton::clicked, game,
        [game, genresModel, genresView]() {
            QVariant removeGenre = genresView->currentIndex().data();
            if (game->genres.removeOne(removeGenre.toString()))
                game->genres.squeeze(); // reduce allocated memory if removed
            genresModel->removeRow(genresView->currentIndex().row()); // -1 when nothing is current: harmless
    });

    auto *description = new QTextEdit(this);
    description->setPlaceholderText("Description");
    description->setText(game->description);

    auto *notes = new QTextEdit(this);
    notes->setPlaceholderText("Personal notes");
    notes->setText(game->notes);

    auto *submit = new QPushButton("Save", this);

    auto *form = new QGridLayout();
    form->addWidget(new QLabel("Game title:", this),    0, 0);
    form->addWidget(gameTitle,                          1, 0, 1, -1); // columnSpan = -1: extend to right edge
    form->addWidget(new QLabel("Platform:", this),      2, 0);
    form->addWidget(platformBox,                        2, 1);
    form->addWidget(new QLabel("Genres:", this),        2, 2, Qt::AlignRight);
    form->addWidget(genresView,                         2, 3, 4, 1);
    form->addWidget(genreInput,                         3, 2);
    form->addWidget(addGenreButton,                     4, 2);
    form->addWidget(removeGenreButton,                  5, 2);
    form->addWidget(description,                        3, 0, -1, 2);
    form->addWidget(notes,                              6, 2, 1, 2);
    form->setColumnStretch(1, 1);

    // Button pushed to the right
    auto *buttonRow = new QHBoxLayout();
    buttonRow->addStretch();
    buttonRow->addWidget(submit);

    // Main vertical layout holds everything
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);
    layout->addLayout(form);
    layout->addStretch();
    layout->addLayout(buttonRow);
}
