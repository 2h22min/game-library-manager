#include "mainwindow.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
#include <QTableView>
#include <QMessageBox>
#include <QJsonArray>
#include <QJsonObject>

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

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    central = new QWidget;
    model = new GameLibraryModel(central);
    netManager = new QNetworkAccessManager(this);
    netReply = nullptr;

    QNetworkRequest req{QUrl(QString("http://localhost:3000/games/basic"))};
    netReply = netManager->get(req);
    connect(netReply,&QNetworkReply::readyRead,this,&MainWindow::readData);
    connect(netReply,&QNetworkReply::finished,this,&MainWindow::finishReading);

    resize(720, 480);
    setWindowTitle("Videogame Library Manager");
    setTableView();
    setCentralWidget(central);
}

QWidget* MainWindow::setTableView()
{
    auto *proxy = new QSortFilterProxyModel(central);        // a layer between model and view
    proxy->setSourceModel(model);
    proxy->setFilterKeyColumn(0);
    proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);

    auto *table = new QTableView(central);
    table->setModel(proxy);                                 // the VIEW gets the proxy, not the model
    configureTable(table);
    table->setSortingEnabled(true);                         // click a column header to sort
    table->sortByColumn(-1, Qt::AscendingOrder);            // ...but start unsorted

    auto *filter = new QLineEdit(central);
    filter->setPlaceholderText("Filter games...");
    filter->setClearButtonEnabled(true);
    QObject::connect(filter, &QLineEdit::textChanged, proxy,
                     &QSortFilterProxyModel::setFilterFixedString);

    auto *info = new QLabel(central);
    auto updateInfo = [proxy, this, info]() {
        info->setText(QString("%1 of %2 games shown").arg(proxy->rowCount()).arg(model->rowCount()));
    };
    updateInfo();
    QObject::connect(proxy, &QSortFilterProxyModel::rowsInserted, central, updateInfo);
    QObject::connect(proxy, &QSortFilterProxyModel::rowsRemoved, central, updateInfo);

    auto *removeButton = new QPushButton("Remove selected rows", central);
    QObject::connect(removeButton, &QPushButton::clicked, central, [table, proxy, this]() {
        QList<int> rows;
        for (const QModelIndex &proxyIndex : table->selectionModel()->selectedRows()) {
            rows << proxy->mapToSource(proxyIndex).row();
        }
        std::sort(rows.begin(), rows.end(), std::greater<int>());
        for (int row : rows)
            model->removeRow(row);          // remove from the SOURCE model
    });

    auto *layout = new QVBoxLayout(central);
    layout->addWidget(filter);
    layout->addWidget(table, 1);
    layout->addWidget(info);
    layout->addWidget(removeButton);
    return central;
}

void MainWindow::readData()
{
    dataBuffer.append(netReply->readAll());
}

void MainWindow::finishReading()
{
    if (netReply->error() != QNetworkReply::NoError) {
        qDebug() << "Error: " << netReply->errorString();
        QMessageBox::warning(this,"Error",QString("Request[Error] : %1").arg(netReply->errorString()));
    } else {
        //CONVERT THE DATA FROM A JSON DOC TO A JSON ARRAY
        QJsonArray gamesInfo = QJsonDocument::fromJson(dataBuffer).array();

        for (auto gameDataRef : gamesInfo) {
            QJsonObject gameData = gameDataRef.toObject();  // convert JsonValueRef
            Game *game = new Game(gameData);
            model->appendGameRow(game);
        }
    }
}

MainWindow::~MainWindow() = default;
