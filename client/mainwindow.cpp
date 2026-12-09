#include "mainwindow.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QAbstractItemView>
#include <QStandardItemModel>
#include <QTableView>
#include <QMessageBox>
#include <QJsonArray>
#include <QJsonObject>
#include <QMenuBar>
#include <QMenu>
#include <QSettings>
#include <QAbstractItemModel>
#include <QApplication>

//[helpers]
static void configureTable(QTableView *table)
{
    table->setSelectionBehavior(QAbstractItemView::SelectRows);   // click = the whole row
    table->setAlternatingRowColors(true);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->setColumnWidth(0, 60);
}
//[/helpers]

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    home = new QWidget(this);
    model = new GameLibraryModel(home);
    details = new GameDetails(this);
    connect(details, &GameDetails::savedDetails, this, [this]() {
        savingGame = details->game;

        auto oldPlatform = model->getPlatform(savingGame.platform.platform_id);
        if (!model->platforms.contains(savingGame.platform.platform_id)
            || oldPlatform.name != savingGame.platform.name) {
            savingGame.platform.platform_id = model->platforms.count();
        }
        cachePlatform(savingGame.platform);

        if (savingGame._id.isEmpty())
            savingGame._id = QString("%1").arg(model->games.count());
        if (offline) {
            model->games.insert(savingGame._id, savingGame);
            saveFile(m_path);
            openHome(); // reload all games after save
        } else saveGameCloud();    // synchronize cloud database
    });
    connect(details, &GameDetails::backClicked, this, &MainWindow::openHome);

    central = new QStackedWidget;
    central->addWidget(home);
    central->addWidget(details);

    netManager = new QNetworkAccessManager(this);
    netReply = nullptr;

    resize(720, 480);
    setWindowTitle("Videogame Library Manager");
    setTableView();
    setCentralWidget(central);

    auto *newAction = new QAction("&New library", this);
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, &MainWindow::newFile);

    auto *openAction = new QAction("&Open library...", this);
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::open);

    auto *saveAsAction = new QAction("&Save library As...", this);
    saveAsAction->setShortcut(QKeySequence::SaveAs);
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::saveAs);

    loadCloudAction = new QAction("Load library from cloud", this);
    loadCloudAction->setEnabled(!offline);
    connect(loadCloudAction, &QAction::triggered, this, &MainWindow::load);

    saveCloudAction = new QAction("Save library to cloud", this);
    saveCloudAction->setEnabled(!offline);
    connect(saveCloudAction, &QAction::triggered, this, &MainWindow::saveCloud);

    offlineAction = new QAction("Offline mode", this);
    offlineAction->setCheckable(true);
    offlineAction->setChecked(offline);
    connect(offlineAction, &QAction::toggled, this, &MainWindow::setOfflineMode);

    auto *quitAction = new QAction("&Quit", this);
    quitAction->setShortcut(QKeySequence("Ctrl+Q"));
    connect(quitAction, &QAction::triggered, this,
            &QWidget::close); // close() -> closeEvent()

    QMenu *fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction(newAction);
    fileMenu->addAction(openAction);
    fileMenu->addAction(saveAsAction);
    fileMenu->addSeparator();
    fileMenu->addAction(loadCloudAction);
    fileMenu->addAction(saveCloudAction);
    fileMenu->addAction(offlineAction);
    fileMenu->addSeparator();
    fileMenu->addAction(quitAction);

    auto *aboutAction = new QAction("&About this project", this);
    aboutAction->setMenuRole(QAction::AboutRole);
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);

    auto *aboutQtAction = new QAction("About &Qt", this);
    aboutQtAction->setMenuRole(QAction::AboutQtRole);
    connect(aboutQtAction, &QAction::triggered, qApp, &QApplication::aboutQt);

    QMenu *helpMenu = menuBar()->addMenu("&Help");
    helpMenu->addAction(aboutAction);
    helpMenu->addAction(aboutQtAction);

    loadSettings();
    openHome();
}

QWidget* MainWindow::setTableView()
{
    auto *proxy = new QSortFilterProxyModel(home);        // a layer between model and view
    proxy->setSourceModel(model);
    proxy->setFilterKeyColumn(0);
    proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);

    // map details form fields to proxy rows
    modelMapper = new QDataWidgetMapper;
    modelMapper->setModel(proxy);
    modelMapper->addMapping(details->gameTitle, 0);
    modelMapper->addMapping(details->platformBox, 1);
    modelMapper->addMapping(details->notes, 3);

    auto *table = new QTableView(home);
    table->setModel(proxy);                                 // the VIEW gets the proxy, not the model
    configureTable(table);
    table->setSortingEnabled(true);                         // click a column header to sort
    table->sortByColumn(-1, Qt::AscendingOrder);            // ...but start unsorted
    connect(table, &QAbstractItemView::activated, this, &MainWindow::openDetails);

    auto *filter = new QLineEdit(home);
    filter->setPlaceholderText("Filter games by title...");
    filter->setClearButtonEnabled(true);
    connect(filter, &QLineEdit::textChanged, proxy,
                     &QSortFilterProxyModel::setFilterFixedString);

    auto *searchBar = new QLineEdit(home);
    searchBar->setPlaceholderText("Search by title, genres, notes or description");
    searchBar->setClearButtonEnabled(true);

    auto *searchButton = new QPushButton("Search", home);
    auto requestSearch = [this, searchBar]() {
        if (!searchBar->text().isEmpty()) {
            search(searchBar->text());
            backButton->setEnabled(true);
        }};
    connect(searchBar, &QLineEdit::returnPressed, home, requestSearch);
    connect(searchButton, &QPushButton::clicked, home, requestSearch);

    backButton = new QPushButton("Back", home);   // enabled on search results
    connect(backButton, &QPushButton::clicked, this, &MainWindow::openHome);

    auto *info = new QLabel(home);
    auto updateInfo = [proxy, this, info]() {
        info->setText(QString("%1 of %2 games shown").arg(proxy->rowCount()).arg(model->rowCount()));
    };
    updateInfo();
    connect(proxy, &QSortFilterProxyModel::rowsInserted, this, updateInfo);
    connect(proxy, &QSortFilterProxyModel::rowsRemoved, this, updateInfo);

    auto *addButton = new QPushButton("Add game", home);
    connect(addButton, &QPushButton::clicked, this, [proxy, this, filter]() {
        model->insertRow(0, new QStandardItem(filter->text()));
        openDetails(proxy->mapFromSource(model->index(0, 0)));
    });

    auto *removeButton = new QPushButton("Remove selected rows", home);
    connect(removeButton, &QPushButton::clicked, this, [table, proxy, this]() {
        QList<int> rows;
        for (const QModelIndex &proxyIndex : table->selectionModel()->selectedRows()) {
            rows << proxy->mapToSource(proxyIndex).row();
            QString game_id = proxyIndex.data(Qt::UserRole).toString();
            model->games.remove(game_id);
        }
        std::sort(rows.begin(), rows.end(), std::greater<int>());
        for (int row : rows)
            model->removeRow(row);          // remove from the SOURCE model

        saveFile(m_path);
    });

    auto *layout = new QVBoxLayout(home);
    auto *topRow = new QHBoxLayout();
    topRow->addWidget(addButton);
    topRow->addWidget(filter, 1);
    topRow->addWidget(searchBar, 1);
    topRow->addWidget(searchButton);
    topRow->addWidget(backButton);
    layout->addLayout(topRow);
    layout->addWidget(table, 1);
    layout->addWidget(info);
    layout->addWidget(removeButton);
    return home;
}

void MainWindow::setOfflineMode(bool checked) {
    offline = checked;
    offlineAction->setChecked(offline);
    loadCloudAction->setDisabled(offline);
    saveCloudAction->setDisabled(offline);
}

void MainWindow::openHome() {
    central->setCurrentWidget(home);
    backButton->setEnabled(false);
    if (offline) {
        openFile(m_path);
    } else {
        loadCloud();
    }
}

void MainWindow::openDetails(QModelIndex index) {
    QString _id = index.data(Qt::UserRole).toString();
    if (_id.isEmpty()) {
        details->resetForm();
    } else {
        if (offline) {
            details->setGame(model->getGame(_id));
        } else {
            loadGameDetails(_id);
        }
    }
    modelMapper->setCurrentIndex(index.row());
    central->setCurrentWidget(details);
}

void MainWindow::cachePlatform(Platform platform)
{
    model->platforms.insert(platform.platform_id, platform);
    auto platformItems = details->platformsModel->findItems(platform.name, Qt::MatchExactly, 1);
    for (const auto &item : platformItems) {
        details->platformsModel->removeRow(item->row());
    }
    details->loadPlatform(platform);
}

void MainWindow::loadSettings()
{
    QSettings settings;
    setCurrentFile(settings.value("user/file", getDefaultFile()).toString());
    offlineAction->setChecked(settings.value("user/offline", false).toBool());
    restoreGeometry(settings.value("window/geometry").toByteArray());
}

void MainWindow::saveSettings()
{
    QSettings settings;
    settings.setValue("user/offline", offline);
    settings.setValue("window/geometry", saveGeometry());
    settings.setValue("user/file", m_path);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSettings();
    event->accept();
}

void MainWindow::showAbout()
{
    QMessageBox::about(this, "About this project",
        QString("<h3>Videogame Library Manager %1</h3>"
                "<p>Multiplatform course project made with Qt %2.</p>"
                "<p>&copy; 2026 <a href=\"https://github.com/2h22min/game-library-manager\">2h22min</a></p>"
        ).arg(QCoreApplication::applicationVersion(), qVersion()));
}

MainWindow::~MainWindow() = default;
