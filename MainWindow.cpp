#include <QStatusBar>
#include "MainWindow.h"
#include "ShapeCountDelegate.h"

#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QSplitter>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {
    m_db = new DatabaseManager(this);
    if (!m_db->init()) {
        QMessageBox::critical(this, QStringLiteral("Ошибка БД"),
                              QStringLiteral("Не удалось открыть или инициализировать SQLite базу данных."));
    }

    setupUi();
    rebuildSceneFromDatabase();
}

void MainWindow::setupUi() {
    setWindowTitle(QStringLiteral("Лабораторная: Qt + SQLite + Графическая сцена (ООП)"));
    resize(1200, 760);

    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);

    auto *controlsBox = new QGroupBox(QStringLiteral("Создание примитивов и связей"), this);
    auto *controlsLayout = new QHBoxLayout(controlsBox);

    controlsLayout->addWidget(new QLabel(QStringLiteral("Тип:"), this));
    m_kindCombo = new QComboBox(this);
    m_kindCombo->addItem(QStringLiteral("Эллипс"), static_cast<int>(ShapeKind::Ellipse));
    m_kindCombo->addItem(QStringLiteral("Прямоугольник"), static_cast<int>(ShapeKind::Rectangle));
    m_kindCombo->addItem(QStringLiteral("Многоугольник"), static_cast<int>(ShapeKind::Polygon));
    controlsLayout->addWidget(m_kindCombo);

    controlsLayout->addWidget(new QLabel(QStringLiteral("Ширина:"), this));
    m_widthSpin = new QDoubleSpinBox(this);
    m_widthSpin->setRange(20.0, 300.0);
    m_widthSpin->setValue(80.0);
    controlsLayout->addWidget(m_widthSpin);

    controlsLayout->addWidget(new QLabel(QStringLiteral("Высота:"), this));
    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setRange(20.0, 300.0);
    m_heightSpin->setValue(70.0);
    controlsLayout->addWidget(m_heightSpin);

    controlsLayout->addWidget(new QLabel(QStringLiteral("Углы:"), this));
    m_sidesSpin = new QSpinBox(this);
    m_sidesSpin->setRange(3, 12);
    m_sidesSpin->setValue(5);
    controlsLayout->addWidget(m_sidesSpin);

    m_addBtn = new QPushButton(QStringLiteral("Добавить фигуру"), this);
    controlsLayout->addWidget(m_addBtn);

    m_linkModeBtn = new QPushButton(QStringLiteral("Соединить фигуры (режим связи)"), this);
    m_linkModeBtn->setCheckable(true);
    controlsLayout->addWidget(m_linkModeBtn);

    m_deleteBtn = new QPushButton(QStringLiteral("Удалить выбранную"), this);
    controlsLayout->addWidget(m_deleteBtn);

    rootLayout->addWidget(controlsBox);

    auto *filterBox = new QGroupBox(QStringLiteral("Фильтрация таблицы (без удаления из БД)"), this);
    auto *filterLayout = new QHBoxLayout(filterBox);

    filterLayout->addWidget(new QLabel(QStringLiteral("ID фигуры:"), this));
    m_filterIdEdit = new QLineEdit(this);
    m_filterIdEdit->setPlaceholderText(QStringLiteral("напр. 1"));
    m_filterIdEdit->setMaximumWidth(90);
    filterLayout->addWidget(m_filterIdEdit);

    filterLayout->addWidget(new QLabel(QStringLiteral("Тип фигуры:"), this));
    m_filterTypeCombo = new QComboBox(this);
    m_filterTypeCombo->addItems({
        QStringLiteral("Все"),
        QStringLiteral("Эллипс"),
        QStringLiteral("Прямоугольник"),
        QStringLiteral("Многоугольник")
    });
    filterLayout->addWidget(m_filterTypeCombo);

    filterLayout->addWidget(new QLabel(QStringLiteral("Кол-во фигур типа:"), this));
    m_filterCountOpCombo = new QComboBox(this);
    m_filterCountOpCombo->addItems({
        QStringLiteral("="),
        QStringLiteral(">="),
        QStringLiteral("<="),
        QStringLiteral(">"),
        QStringLiteral("<")
    });
    filterLayout->addWidget(m_filterCountOpCombo);

    m_filterCountEdit = new QLineEdit(this);
    m_filterCountEdit->setPlaceholderText(QStringLiteral("напр. 4"));
    m_filterCountEdit->setMaximumWidth(80);
    filterLayout->addWidget(m_filterCountEdit);

    m_resetFilterBtn = new QPushButton(QStringLiteral("Сбросить фильтры"), this);
    filterLayout->addWidget(m_resetFilterBtn);
    filterLayout->addStretch();

    rootLayout->addWidget(filterBox);

    auto *splitter = new QSplitter(Qt::Vertical, this);

    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(-400, -250, 800, 500);
    m_view = new QGraphicsView(m_scene, this);
    m_view->setRenderHint(QPainter::Antialiasing, true);
    splitter->addWidget(m_view);

    m_tableView = new QTableView(this);
    m_tableView->setModel(m_db->model());
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableView->setItemDelegateForColumn(3, new ShapeCountDelegate(this));
    splitter->addWidget(m_tableView);

    splitter->setSizes({420, 260});
    rootLayout->addWidget(splitter);

    setCentralWidget(central);

    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::onAddShapeClicked);
    connect(m_linkModeBtn, &QPushButton::toggled, this, &MainWindow::onToggleLinkMode);
    connect(m_deleteBtn, &QPushButton::clicked, this, &MainWindow::onDeleteSelectedClicked);

    connect(m_filterIdEdit, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(m_filterTypeCombo, &QComboBox::currentTextChanged, this, &MainWindow::onFilterChanged);
    connect(m_filterCountOpCombo, &QComboBox::currentTextChanged, this, &MainWindow::onFilterChanged);
    connect(m_filterCountEdit, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(m_resetFilterBtn, &QPushButton::clicked, this, &MainWindow::onResetFiltersClicked);

    connect(m_db, &DatabaseManager::dataChanged, this, &MainWindow::rebuildSceneFromDatabase);
}

void MainWindow::onAddShapeClicked() {
    const ShapeKind kind = static_cast<ShapeKind>(m_kindCombo->currentData().toInt());
    const int idxCount = m_shapeItems.size();
    const QPointF pos(-250.0 + (idxCount % 6) * 100.0, -120.0 + (idxCount / 6) * 90.0);

    QString err;
    const int newId = m_db->addShape(kind, pos, m_widthSpin->value(), m_heightSpin->value(), m_sidesSpin->value(), &err);
    if (newId < 0) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"), err);
    }
}

void MainWindow::onToggleLinkMode(bool checked) {
    m_linkMode = checked;
    m_pendingFromId = -1;
    if (checked) {
        statusBar()->showMessage(QStringLiteral("Режим связи: выберите первую фигуру на сцене, затем вторую."));
    } else {
        statusBar()->clearMessage();
    }
}

void MainWindow::handleShapeClickedForLinking(int shapeId) {
    if (!m_linkMode) return;

    if (m_pendingFromId < 0) {
        m_pendingFromId = shapeId;
        statusBar()->showMessage(QStringLiteral("Выбрана фигура #%1. Выберите вторую фигуру.").arg(shapeId));
    } else {
        QString err;
        if (!m_db->addConnection(m_pendingFromId, shapeId, &err)) {
            QMessageBox::information(this, QStringLiteral("Связь"), err);
        }
        m_pendingFromId = -1;
        m_linkModeBtn->setChecked(false);
        statusBar()->clearMessage();
    }
}

int MainWindow::selectedShapeIdFromTableOrScene() const {
    const QModelIndex idx = m_tableView->currentIndex();
    if (idx.isValid()) {
        const QModelIndex idIdx = idx.sibling(idx.row(), 0);
        bool ok = false;
        const int id = idIdx.data(Qt::DisplayRole).toInt(&ok);
        if (ok) return id;
    }

    for (QGraphicsItem *item : m_scene->selectedItems()) {
        if (auto *shapeItem = dynamic_cast<GraphicsShapeItem *>(item)) {
            return shapeItem->shapeId();
        }
    }
    return -1;
}

void MainWindow::onDeleteSelectedClicked() {
    const int id = selectedShapeIdFromTableOrScene();
    if (id < 0) {
        QMessageBox::information(this, QStringLiteral("Удаление"), QStringLiteral("Выберите фигуру в таблице или на сцене."));
        return;
    }

    QString err;
    if (!m_db->deleteShape(id, &err)) {
        QMessageBox::warning(this, QStringLiteral("Ошибка удаления"), err);
    }
}

void MainWindow::onFilterChanged() {
    m_db->applyFilter(m_filterIdEdit->text(),
                      m_filterTypeCombo->currentText(),
                      m_filterCountOpCombo->currentText(),
                      m_filterCountEdit->text());
}

void MainWindow::onResetFiltersClicked() {
    m_filterIdEdit->clear();
    m_filterTypeCombo->setCurrentIndex(0);
    m_filterCountOpCombo->setCurrentIndex(0);
    m_filterCountEdit->clear();
    onFilterChanged();
}

void MainWindow::rebuildSceneFromDatabase() {
    m_scene->clear();
    m_shapeItems.clear();
    m_linkItems.clear();

    const QVector<ShapeData> shapes = m_db->fetchAllShapes();
    for (const ShapeData &s : shapes) {
        auto *item = new GraphicsShapeItem(s, [this](int shapeId, const QPointF &newPos) {
            if (m_linkMode) {
                handleShapeClickedForLinking(shapeId);
            }
            m_db->updateShapePosition(shapeId, newPos);
        });
        m_scene->addItem(item);
        m_shapeItems.insert(s.id, item);
    }

    const QVector<QPair<int, int>> conns = m_db->fetchAllConnections();
    for (const auto &c : conns) {
        GraphicsShapeItem *a = m_shapeItems.value(c.first, nullptr);
        GraphicsShapeItem *b = m_shapeItems.value(c.second, nullptr);
        if (a && b) {
            auto *link = new GraphicsLinkItem(c.first, c.second, a, b);
            m_scene->addItem(link);
            m_linkItems.append(link);
        }
    }
}
