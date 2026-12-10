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

    platformsModel = new QStandardItemModel(this);

    QCompleter *platformCompleter = new QCompleter(this);
    platformCompleter->setModel(platformsModel);
    platformCompleter->setCompletionColumn(1);
    platformCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    platformCompleter->setCompletionMode(QCompleter::InlineCompletion);
    platformCompleter->setFilterMode(Qt::MatchContains);

    platformBox = new QComboBox(this);
    platformBox->setEditable(true);
    platformBox->setCompleter(platformCompleter);
    QObject::connect(platformBox, &QComboBox::editTextChanged,
                     this, &GameDetails::setMapperIndexFromName);
    platformID = new QSpinBox(this);
    platformID->setEnabled(false);
    platformNotes = new QLineEdit(this);
    platformURL = new QLineEdit(this);

    platformsMapper = new QDataWidgetMapper;
    platformsMapper->setModel(platformsModel);
    platformsMapper->addMapping(platformID, 0);
    platformsMapper->addMapping(platformNotes, 2);
    platformsMapper->addMapping(platformURL, 3);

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
    submit->setEnabled(false);
    QObject::connect(submit, &QPushButton::clicked, this, [this]() {
        game.title = gameTitle->text();
        game.platform.name = platformBox->currentText();
        game.description = description->toPlainText();
        game.genres.swap(currentGenres);
        game.notes = notes->toPlainText();

        game.platform.platform_id = platformID->value();
        game.platform.notes = platformNotes->text();
        game.platform.URL = platformURL->text();
        emit savedDetails();
    });
    QObject::connect(gameTitle, &QLineEdit::textChanged, this,
        [submit](QString title) { submit->setDisabled(title.isEmpty()); });

    removeButton = new QPushButton("Remove from library", this);
    QObject::connect(removeButton, &QPushButton::clicked, this, [this]() {
        emit removeClicked();
    });

    auto *form = new QGridLayout();
    form->addWidget(new QLabel("Game title:", this),    0, 0);
    form->addWidget(gameTitle,                          1, 0, 1, -1); // columnSpan = -1: extend to right edge
    form->addWidget(description,                        2, 0, 4, 1);
    form->addWidget(new QLabel("Personal notes", this), 6, 0);
    form->addWidget(notes,                              7, 0, 3, 1);
    form->addWidget(new QLabel("Genres:", this),        2, 1, Qt::Alignment({Qt::AlignBottom, Qt::AlignHCenter}));
    form->addWidget(genresView,                         2, 2, 4, 1);
    form->addWidget(genreInput,                         3, 1);
    form->addWidget(addGenreButton,                     4, 1);
    form->addWidget(removeGenreButton,                  5, 1);
    form->addWidget(new QLabel("Platform:", this),      6, 1, Qt::AlignHCenter);
    form->addWidget(platformBox,                        6, 2);
    form->addWidget(new QLabel("ID", this),             7, 1, Qt::AlignRight);
    form->addWidget(platformID,                         7, 2);
    form->addWidget(new QLabel("Notes", this),          8, 1, Qt::AlignRight);
    form->addWidget(platformNotes,                      8, 2);
    form->addWidget(new QLabel("URL:", this),           9, 1, Qt::AlignRight);
    form->addWidget(platformURL,                        9, 2);
    form->setColumnStretch(0, 3);
    form->setColumnStretch(2, 2);

    // Button pushed to the right
    auto *buttonRow = new QHBoxLayout();
    buttonRow->addStretch();
    buttonRow->addWidget(removeButton);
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

void GameDetails::setMapperIndexFromName(QString name)
{
    auto platformItems = platformsModel->findItems(
        name, Qt::MatchFixedString, 1);  // case-insensitive
    if (platformItems.isEmpty())    // no matches
        platformsMapper->setCurrentIndex(0);    // new platform row
    else
        platformsMapper->setCurrentIndex(platformItems.first()->row());
}

void GameDetails::setGame(Game game)  {
    this->game = game;
    setMapperIndexFromName(game.platform.name);
    if (!platformBox->currentText().isEmpty()) {
        platformBox->setEnabled(false);
    }
    currentGenres = game.genres;
    genresModel->setStringList(currentGenres);
    description->setText(game.description);
    removeButton->show();
}

void GameDetails::resetForm() {
    this->game = Game();
    gameTitle->clear();
    platformBox->setEnabled(true);
    platformsModel->insertRow(0);
    platformsMapper->setCurrentIndex(0);
    currentGenres.clear();
    genresModel->setStringList(currentGenres);
    description->clear();
    notes->clear();
    removeButton->hide();
}

void GameDetails::loadPlatform(Platform platform) {
    auto boxItemIndex = platformBox->findText(platform.name);
    if (boxItemIndex == -1) {   // add new
        platformBox->addItem(platform.name);
        boxItemIndex = platformBox->findText(platform.name);
    }
    auto IdItem = new QStandardItem();
    IdItem->setData(platform.platform_id, Qt::EditRole);
    platformsModel->setItem(boxItemIndex, 0, IdItem);
    platformsModel->setItem(boxItemIndex, 1, new QStandardItem(platform.name));
    platformsModel->setItem(boxItemIndex, 2, new QStandardItem(platform.notes));
    platformsModel->setItem(boxItemIndex, 3, new QStandardItem(platform.URL));
}
