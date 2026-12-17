#pragma once

#include "ShapeTypes.h"

#include <QObject>
#include <QSqlDatabase>
#include <QSqlTableModel>
#include <QVector>

class DatabaseManager : public QObject {
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    bool init(const QString &dbPath = QStringLiteral("shapes_lab.sqlite"));
    QSqlTableModel *model() const { return m_model; }

    int addShape(ShapeKind kind,
                 const QPointF &pos,
                 double width,
                 double height,
                 int sides,
                 QString *errorOut = nullptr);

    bool updateShapePosition(int shapeId, const QPointF &pos, QString *errorOut = nullptr);
    bool addConnection(int fromId, int toId, QString *errorOut = nullptr);
    bool deleteShape(int shapeId, QString *errorOut = nullptr);

    QVector<ShapeData> fetchAllShapes() const;
    QVector<QPair<int, int>> fetchAllConnections() const;

    void applyFilter(const QString &idText,
                     const QString &typeFilter,
                     const QString &countOp,
                     const QString &countValueText);

signals:
    void dataChanged();

private:
    bool createTables(QString *errorOut);
    bool migrateConnectedIdsColumn(QString *errorOut);
    bool recalculateTypeCounts(QString *errorOut);
    bool refreshConnectedIdsColumn(QString *errorOut);

    QSqlDatabase m_db;
    QSqlTableModel *m_model = nullptr;
};
