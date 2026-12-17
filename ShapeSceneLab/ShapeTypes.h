#pragma once

#include <QColor>
#include <QPointF>
#include <QPolygonF>
#include <QString>
#include <QVector>
#include <QtMath>

enum class ShapeKind {
    Ellipse,
    Rectangle,
    Polygon
};

struct ShapeData {
    int id = -1;
    ShapeKind kind = ShapeKind::Rectangle;
    QPointF pos{0.0, 0.0};
    double width = 80.0;
    double height = 60.0;
    int sides = 5;
    QVector<int> connectedIds;
    int typeCount = 0;

    static QString kindToString(ShapeKind k) {
        switch (k) {
        case ShapeKind::Ellipse:   return QStringLiteral("Ellipse");
        case ShapeKind::Rectangle: return QStringLiteral("Rectangle");
        case ShapeKind::Polygon:   return QStringLiteral("Polygon");
        }
        return QStringLiteral("Rectangle");
    }

    static ShapeKind kindFromString(const QString &s) {
        const QString lower = s.trimmed().toLower();
        if (lower == QLatin1String("ellipse") || lower == QLatin1String("эллипс")) {
            return ShapeKind::Ellipse;
        }
        if (lower == QLatin1String("polygon") || lower == QLatin1String("многоугольник")) {
            return ShapeKind::Polygon;
        }
        return ShapeKind::Rectangle;
    }

    static QString kindToRu(ShapeKind k) {
        switch (k) {
        case ShapeKind::Ellipse:   return QStringLiteral("Эллипс");
        case ShapeKind::Rectangle: return QStringLiteral("Прямоугольник");
        case ShapeKind::Polygon:   return QStringLiteral("Многоугольник");
        }
        return QStringLiteral("Прямоугольник");
    }

    static QPolygonF makeRegularPolygon(int sidesCount, double radiusX, double radiusY) {
        const int n = qMax(3, sidesCount);
        QPolygonF poly;
        poly.reserve(n);
        for (int i = 0; i < n; ++i) {
            const double angle = -M_PI / 2.0 + (2.0 * M_PI * i) / n;
            poly << QPointF(qCos(angle) * radiusX, qSin(angle) * radiusY);
        }
        return poly;
    }
};
