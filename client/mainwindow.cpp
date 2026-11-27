#include "mainwindow.h"

#include "game.h"
#include "platform.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
#include <QTableView>

//[helpers]
static QStandardItemModel *GameLibraryModel(QObject *parent)
{
    auto *model = new QStandardItemModel(0, 4, parent);
    model->setHorizontalHeaderLabels({"Title", "Platform", "Genres", "Notes"});

    Game gameExample;
    gameExample.title = "Risk of Rain 2";
    gameExample.platform = Platform();
    gameExample.platform.name = "Steam";
    const Game games[] = { gameExample };

    for (const Game &g : games) {
        auto *gameTitle = new QStandardItem(g.title);
        auto *platformName = new QStandardItem(g.platform.name);
        platformName->setTextAlignment(Qt::AlignCenter);

        model->appendRow({gameTitle, platformName});
    }
    return model;
}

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
    resize(720, 480);
    setWindowTitle("Videogame Library Manager");
    QWidget *central = setTableView();
    setCentralWidget(central);
}

QWidget *setTableView()
{
    auto *window = new QWidget;
    QStandardItemModel *model = GameLibraryModel(window);
    auto *proxy = new QSortFilterProxyModel(window);        // a layer between model and view
    proxy->setSourceModel(model);
    proxy->setFilterKeyColumn(0);
    proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);

    auto *table = new QTableView(window);
    table->setModel(proxy);                                 // the VIEW gets the proxy, not the model
    configureTable(table);
    table->setSortingEnabled(true);                         // click a column header to sort
    table->sortByColumn(-1, Qt::AscendingOrder);            // ...but start unsorted

    auto *filter = new QLineEdit(window);
    filter->setPlaceholderText("Filter games...");
    filter->setClearButtonEnabled(true);
    QObject::connect(filter, &QLineEdit::textChanged, proxy,
                     &QSortFilterProxyModel::setFilterFixedString);

    auto *info = new QLabel(window);
    auto updateInfo = [proxy, model, info]() {
        info->setText(QString("%1 of %2 games shown").arg(proxy->rowCount()).arg(model->rowCount()));
    };
    updateInfo();
    QObject::connect(proxy, &QSortFilterProxyModel::rowsInserted, window, updateInfo);
    QObject::connect(proxy, &QSortFilterProxyModel::rowsRemoved, window, updateInfo);

    auto *removeButton = new QPushButton("Remove selected rows", window);
    QObject::connect(removeButton, &QPushButton::clicked, window, [table, proxy, model]() {
        QList<int> rows;
        for (const QModelIndex &proxyIndex : table->selectionModel()->selectedRows()) {
            rows << proxy->mapToSource(proxyIndex).row();
        }
        std::sort(rows.begin(), rows.end(), std::greater<int>());
        for (int row : rows)
            model->removeRow(row);          // remove from the SOURCE model
    });

    auto *layout = new QVBoxLayout(window);
    layout->addWidget(filter);
    layout->addWidget(table, 1);
    layout->addWidget(info);
    layout->addWidget(removeButton);
    return window;
}

MainWindow::~MainWindow() = default;
