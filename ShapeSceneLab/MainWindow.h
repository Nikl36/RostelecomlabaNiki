#pragma once

#include "DatabaseManager.h"
#include "GraphicsItems.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QLineEdit>
#include <QMainWindow>
#include <QMap>
#include <QPushButton>
#include <QSpinBox>
#include <QTableView>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onAddShapeClicked();
    void onToggleLinkMode(bool checked);
    void onDeleteSelectedClicked();
    void onFilterChanged();
    void onResetFiltersClicked();
    void rebuildSceneFromDatabase();

private:
    void setupUi();
    int selectedShapeIdFromTableOrScene() const;
    void handleShapeClickedForLinking(int shapeId);

    DatabaseManager *m_db = nullptr;

    QComboBox *m_kindCombo = nullptr;
    QDoubleSpinBox *m_widthSpin = nullptr;
    QDoubleSpinBox *m_heightSpin = nullptr;
    QSpinBox *m_sidesSpin = nullptr;
    QPushButton *m_addBtn = nullptr;
    QPushButton *m_linkModeBtn = nullptr;
    QPushButton *m_deleteBtn = nullptr;

    QLineEdit *m_filterIdEdit = nullptr;
    QComboBox *m_filterTypeCombo = nullptr;
    QComboBox *m_filterCountOpCombo = nullptr;
    QLineEdit *m_filterCountEdit = nullptr;
    QPushButton *m_resetFilterBtn = nullptr;

    QGraphicsScene *m_scene = nullptr;
    QGraphicsView *m_view = nullptr;
    QTableView *m_tableView = nullptr;

    bool m_linkMode = false;
    int m_pendingFromId = -1;

    QMap<int, GraphicsShapeItem *> m_shapeItems;
    QVector<GraphicsLinkItem *> m_linkItems;
};
