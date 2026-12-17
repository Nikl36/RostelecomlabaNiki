#include "DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QVariant>
#include <QtAlgorithms>

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent) {}

DatabaseManager::~DatabaseManager() {
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::init(const QString &dbPath) {
    if (QSqlDatabase::contains(QStringLiteral("qt_sql_default_connection"))) {
        m_db = QSqlDatabase::database(QStringLiteral("qt_sql_default_connection"));
    } else {
        m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"));
    }

    m_db.setDatabaseName(dbPath);
    if (!m_db.open()) {
        return false;
    }

    QSqlQuery pragmaQuery(m_db);
    pragmaQuery.exec(QStringLiteral("PRAGMA foreign_keys = ON;"));

    QString err;
    if (!createTables(&err)) {
        return false;
    }

    recalculateTypeCounts(&err);
    refreshConnectedIdsColumn(&err);

    m_model = new QSqlTableModel(this, m_db);
    m_model->setTable(QStringLiteral("shapes"));
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setSort(0, Qt::AscendingOrder);

    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("ID фигуры"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("Тип фигуры"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("Связанные ID"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("Кол-во типа (иконки)"));
    m_model->setHeaderData(4, Qt::Horizontal, QStringLiteral("X"));
    m_model->setHeaderData(5, Qt::Horizontal, QStringLiteral("Y"));
    m_model->setHeaderData(6, Qt::Horizontal, QStringLiteral("Ширина"));
    m_model->setHeaderData(7, Qt::Horizontal, QStringLiteral("Высота"));
    m_model->setHeaderData(8, Qt::Horizontal, QStringLiteral("Углы"));

    m_model->select();
    return true;
}

bool DatabaseManager::createTables(QString *errorOut) {
    QSqlQuery q(m_db);

    const QString sqlShapes = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS shapes ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  shape_type TEXT NOT NULL,"
        "  connected_ids TEXT NOT NULL DEFAULT '',"
        "  type_count INTEGER NOT NULL DEFAULT 0,"
        "  pos_x REAL NOT NULL DEFAULT 0,"
        "  pos_y REAL NOT NULL DEFAULT 0,"
        "  width REAL NOT NULL DEFAULT 80,"
        "  height REAL NOT NULL DEFAULT 60,"
        "  sides INTEGER NOT NULL DEFAULT 5"
        ");"
    );
    if (!q.exec(sqlShapes)) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }

    const QString sqlConnections = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS connections ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  from_id INTEGER NOT NULL,"
        "  to_id INTEGER NOT NULL,"
        "  FOREIGN KEY (from_id) REFERENCES shapes(id) ON DELETE CASCADE,"
        "  FOREIGN KEY (to_id) REFERENCES shapes(id) ON DELETE CASCADE,"
        "  UNIQUE(from_id, to_id)"
        ");"
    );
    if (!q.exec(sqlConnections)) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }

    return true;
}

int DatabaseManager::addShape(ShapeKind kind,
                            const QPointF &pos,
                            double width,
                            double height,
                            int sides,
                            QString *errorOut) {
    if (!m_db.transaction()) {
        if (errorOut) *errorOut = m_db.lastError().text();
        return -1;
    }

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO shapes (shape_type, connected_ids, type_count, pos_x, pos_y, width, height, sides) "
        "VALUES (:type, '', 1, :x, :y, :w, :h, :sides);"
    ));
    q.bindValue(QStringLiteral(":type"), ShapeData::kindToString(kind));
    q.bindValue(QStringLiteral(":x"), pos.x());
    q.bindValue(QStringLiteral(":y"), pos.y());
    q.bindValue(QStringLiteral(":w"), width);
    q.bindValue(QStringLiteral(":h"), height);
    q.bindValue(QStringLiteral(":sides"), sides);

    if (!q.exec()) {
        m_db.rollback();
        if (errorOut) *errorOut = q.lastError().text();
        return -1;
    }

    const int newId = q.lastInsertId().toInt();

    if (!recalculateTypeCounts(errorOut) || !refreshConnectedIdsColumn(errorOut)) {
        m_db.rollback();
        return -1;
    }

    if (!m_db.commit()) {
        if (errorOut) *errorOut = m_db.lastError().text();
        return -1;
    }

    if (m_model) {
        m_model->select();
    }
    emit dataChanged();
    return newId;
}

bool DatabaseManager::updateShapePosition(int shapeId, const QPointF &pos, QString *errorOut) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "UPDATE shapes SET pos_x = :x, pos_y = :y WHERE id = :id;"
    ));
    q.bindValue(QStringLiteral(":x"), pos.x());
    q.bindValue(QStringLiteral(":y"), pos.y());
    q.bindValue(QStringLiteral(":id"), shapeId);

    if (!q.exec()) {
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }

    if (m_model) {
        m_model->select();
    }
    return true;
}

bool DatabaseManager::addConnection(int fromId, int toId, QString *errorOut) {
    if (fromId == toId) {
        if (errorOut) *errorOut = QStringLiteral("Нельзя соединить фигуру саму с собой.");
        return false;
    }

    const int a = qMin(fromId, toId);
    const int b = qMax(fromId, toId);

    if (!m_db.transaction()) {
        if (errorOut) *errorOut = m_db.lastError().text();
        return false;
    }

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT OR IGNORE INTO connections (from_id, to_id) VALUES (:a, :b);"
    ));
    q.bindValue(QStringLiteral(":a"), a);
    q.bindValue(QStringLiteral(":b"), b);

    if (!q.exec()) {
        m_db.rollback();
        if (errorOut) *errorOut = q.lastError().text();
        return false;
    }

    if (!refreshConnectedIdsColumn(errorOut)) {
        m_db.rollback();
        return false;
    }

    if (!m_db.commit()) {
        if (errorOut) *errorOut = m_db.lastError().text();
        return false;
    }

    if (m_model) {
        m_model->select();
    }
    emit dataChanged();
    return true;
}

bool DatabaseManager::deleteShape(int shapeId, QString *errorOut) {
    if (!m_db.transaction()) {
        if (errorOut) *errorOut = m_db.lastError().text();
        return false;
    }

    QSqlQuery delConn(m_db);
    delConn.prepare(QStringLiteral(
        "DELETE FROM connections WHERE from_id = :id OR to_id = :id;"
    ));
    delConn.bindValue(QStringLiteral(":id"), shapeId);
    if (!delConn.exec()) {
        m_db.rollback();
        if (errorOut) *errorOut = delConn.lastError().text();
        return false;
    }

    QSqlQuery delShape(m_db);
    delShape.prepare(QStringLiteral("DELETE FROM shapes WHERE id = :id;"));
    delShape.bindValue(QStringLiteral(":id"), shapeId);
    if (!delShape.exec()) {
        m_db.rollback();
        if (errorOut) *errorOut = delShape.lastError().text();
        return false;
    }

    if (!recalculateTypeCounts(errorOut) || !refreshConnectedIdsColumn(errorOut)) {
        m_db.rollback();
        return false;
    }

    if (!m_db.commit()) {
        if (errorOut) *errorOut = m_db.lastError().text();
        return false;
    }

    if (m_model) {
        m_model->select();
    }
    emit dataChanged();
    return true;
}

bool DatabaseManager::recalculateTypeCounts(QString *errorOut) {
    QSqlQuery countQuery(m_db);
    if (!countQuery.exec(QStringLiteral("SELECT shape_type, COUNT(*) FROM shapes GROUP BY shape_type;"))) {
        if (errorOut) *errorOut = countQuery.lastError().text();
        return false;
    }

    QSqlQuery upd(m_db);
    upd.prepare(QStringLiteral("UPDATE shapes SET type_count = :cnt WHERE shape_type = :type;"));

    while (countQuery.next()) {
        const QString typeStr = countQuery.value(0).toString();
        const int cnt = countQuery.value(1).toInt();
        upd.bindValue(QStringLiteral(":cnt"), cnt);
        upd.bindValue(QStringLiteral(":type"), typeStr);
        if (!upd.exec()) {
            if (errorOut) *errorOut = upd.lastError().text();
            return false;
        }
    }
    return true;
}

bool DatabaseManager::refreshConnectedIdsColumn(QString *errorOut) {
    QSqlQuery idsQuery(m_db);
    if (!idsQuery.exec(QStringLiteral("SELECT id FROM shapes;"))) {
        if (errorOut) *errorOut = idsQuery.lastError().text();
        return false;
    }

    QVector<int> allIds;
    while (idsQuery.next()) {
        allIds.append(idsQuery.value(0).toInt());
    }

    QSqlQuery connQuery(m_db);
    if (!connQuery.exec(QStringLiteral("SELECT from_id, to_id FROM connections;"))) {
        if (errorOut) *errorOut = connQuery.lastError().text();
        return false;
    }

    QMap<int, QVector<int>> adj;
    while (connQuery.next()) {
        const int a = connQuery.value(0).toInt();
        const int b = connQuery.value(1).toInt();
        adj[a].append(b);
        adj[b].append(a);
    }

    QSqlQuery upd(m_db);
    upd.prepare(QStringLiteral("UPDATE shapes SET connected_ids = :list WHERE id = :id;"));

    for (int id : allIds) {
        QVector<int> neighbors = adj.value(id);
        std::sort(neighbors.begin(), neighbors.end());
        neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());

        QStringList parts;
        parts.reserve(neighbors.size());
        for (int nId : neighbors) {
            parts << QString::number(nId);
        }

        upd.bindValue(QStringLiteral(":list"), parts.join(QStringLiteral(", ")));
        upd.bindValue(QStringLiteral(":id"), id);
        if (!upd.exec()) {
            if (errorOut) *errorOut = upd.lastError().text();
            return false;
        }
    }

    return true;
}

QVector<ShapeData> DatabaseManager::fetchAllShapes() const {
    QVector<ShapeData> result;
    QSqlQuery q(m_db);
    q.exec(QStringLiteral(
        "SELECT id, shape_type, connected_ids, type_count, pos_x, pos_y, width, height, sides "
        "FROM shapes ORDER BY id ASC;"
    ));

    while (q.next()) {
        ShapeData s;
        s.id = q.value(0).toInt();
        s.kind = ShapeData::kindFromString(q.value(1).toString());
        const QString connStr = q.value(2).toString();
        if (!connStr.trimmed().isEmpty()) {
            for (const QString &tok : connStr.split(QLatin1Char(','), Qt::SkipEmptyParts)) {
                bool ok = false;
                const int v = tok.trimmed().toInt(&ok);
                if (ok) s.connectedIds.append(v);
            }
        }
        s.typeCount = q.value(3).toInt();
        s.pos = QPointF(q.value(4).toDouble(), q.value(5).toDouble());
        s.width = q.value(6).toDouble();
        s.height = q.value(7).toDouble();
        s.sides = q.value(8).toInt();
        result.append(s);
    }
    return result;
}

QVector<QPair<int, int>> DatabaseManager::fetchAllConnections() const {
    QVector<QPair<int, int>> result;
    QSqlQuery q(m_db);
    q.exec(QStringLiteral("SELECT from_id, to_id FROM connections ORDER BY id ASC;"));
    while (q.next()) {
        result.append({q.value(0).toInt(), q.value(1).toInt()});
    }
    return result;
}

void DatabaseManager::applyFilter(const QString &idText,
                                const QString &typeFilter,
                                const QString &countOp,
                                const QString &countValueText) {
    if (!m_model) return;

    QStringList clauses;

    const QString trimmedId = idText.trimmed();
    if (!trimmedId.isEmpty()) {
        bool ok = false;
        const int exactId = trimmedId.toInt(&ok);
        if (ok) {
            clauses << QStringLiteral("id = %1").arg(exactId);
        } else {
            clauses << QStringLiteral("CAST(id AS TEXT) LIKE '%%1%'").arg(trimmedId);
        }
    }

    if (typeFilter != QStringLiteral("Все")) {
        const ShapeKind k = ShapeData::kindFromString(typeFilter);
        clauses << QStringLiteral("shape_type = '%1'").arg(ShapeData::kindToString(k));
    }

    const QString trimmedCount = countValueText.trimmed();
    if (!trimmedCount.isEmpty()) {
        bool ok = false;
        const int cntVal = trimmedCount.toInt(&ok);
        if (ok) {
            QString sqlOp = QStringLiteral("=");
            if (countOp == QStringLiteral(">")) sqlOp = QStringLiteral(">");
            else if (countOp == QStringLiteral("<")) sqlOp = QStringLiteral("<");
            else if (countOp == QStringLiteral(">=")) sqlOp = QStringLiteral(">=");
            else if (countOp == QStringLiteral("<=")) sqlOp = QStringLiteral("<=");

            clauses << QStringLiteral("type_count %1 %2").arg(sqlOp).arg(cntVal);
        }
    }

    m_model->setFilter(clauses.join(QStringLiteral(" AND ")));
    m_model->select();
}
