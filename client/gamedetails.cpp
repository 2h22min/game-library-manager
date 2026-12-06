#include "gamedetails.h"

#include <QCompleter>
#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QPushButton>
#include <QSpinBox>

GameDetails::GameDetails(QWidget *parent)
    : QWidget{parent}
{
    gameTitle = new QLineEdit(this);
    gameTitle->setPlaceholderText("Game title");

    platformBox = new QComboBox(this);
    QStringList platformExamples = {"Steam", "Epic Games", "PlayStation",
                                    "Nintendo Switch"};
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

    genresModel = new QStringListModel(this);

    auto *genresView = new QListView(this);
    genresView->setModel(genresModel);

    QStringList genreExamples = {"Puzzle", "FPS", "Roguelike", "3D Platformer"};
    for (const QString &genreName : genreExamples) {
        savedGenres << genreName;
    }

    QCompleter *genreCompleter = new QCompleter(savedGenres, this);
    genreCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    genreCompleter->setFilterMode(Qt::MatchContains);

    genreInput = new QLineEdit(this);
    genreInput->setPlaceholderText("e.g. Puzzle, FPS");
    genreInput->setCompleter(genreCompleter);

    auto *addGenreButton = new QPushButton("Add", this);
    auto *removeGenreButton = new QPushButton("Remove selected", this);
    QObject::connect(addGenreButton, &QPushButton::clicked, this, [this]() {
        QString newGenre = genreInput->text();
        if (newGenre.isEmpty())
            return;
        if (!currentGenres.contains(newGenre, Qt::CaseInsensitive))
            currentGenres.append(newGenre);
        genresModel->setStringList(currentGenres);
        genreInput->clear();
    });
    QObject::connect(removeGenreButton, &QPushButton::clicked, this,
        [this, genresView]() {
            QVariant removeGenre = genresView->currentIndex().data();
            if (currentGenres.removeOne(removeGenre.toString()))
                currentGenres.squeeze(); // reduce allocated memory if removed
            genresModel->removeRow(genresView->currentIndex().row()); // -1 when nothing is current: harmless
    });

    description = new QTextEdit(this);
    description->setPlaceholderText("Description");

    notes = new QTextEdit(this);
    notes->setPlaceholderText("Personal notes");

    auto *back = new QPushButton("Back", this);
    QObject::connect(back, &QPushButton::clicked, this, [this]() {
        emit backClicked();
    });

    auto *submit = new QPushButton("Save", this);
    QObject::connect(submit, &QPushButton::clicked, this, [this]() {
        game->title = gameTitle->text();
        game->platform.name = platformBox->currentText();
        game->description = description->toPlainText();
        game->genres.swap(currentGenres);
        game->notes = notes->toPlainText();
        emit savedDetails();
    });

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
    buttonRow->addWidget(back);
    buttonRow->addWidget(submit);

    // Main vertical layout holds everything
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);
    layout->addLayout(form);
    layout->addStretch();
    layout->addLayout(buttonRow);
}

void GameDetails::setGame(Game *game)  {
    this->game = game;
    if (!game->platform.name.isEmpty())
        platformBox->setEnabled(false);
    currentGenres = game->genres;
    genresModel->setStringList(currentGenres);
    description->setText(game->description);
}

void GameDetails::resetForm() {
    this->game = new Game;
    gameTitle->clear();
    platformBox->setEnabled(true);
    currentGenres.clear();
    genresModel->setStringList(currentGenres);
    description->clear();
    notes->clear();
}
