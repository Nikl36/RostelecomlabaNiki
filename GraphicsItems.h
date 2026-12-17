#pragma once

#include "ShapeTypes.h"

#include <QGraphicsItem>
#include <QGraphicsLineItem>
#include <QPen>
#include <functional>

class GraphicsLinkItem;

class GraphicsShapeItem : public QGraphicsItem {
public:
    using MovedCallback = std::function<void(int shapeId, const QPointF &newPos)>;

    GraphicsShapeItem(const ShapeData &data, MovedCallback onMoved, QGraphicsItem *parent = nullptr);

    int shapeId() const { return m_id; }
    ShapeKind kind() const { return m_kind; }
    QPointF centerScenePos() const { return scenePos(); }

    void addLink(GraphicsLinkItem *link);
    void removeLink(GraphicsLinkItem *link);
    void updateLinks();

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;

private:
    int m_id;
    ShapeKind m_kind;
    double m_width;
    double m_height;
    QPolygonF m_polygon;
    MovedCallback m_onMoved;
    QVector<GraphicsLinkItem *> m_links;
};

class GraphicsLinkItem : public QGraphicsLineItem {
public:
    GraphicsLinkItem(int fromId, int toId, GraphicsShapeItem *fromItem, GraphicsShapeItem *toItem, QGraphicsItem *parent = nullptr);

    int fromId() const { return m_fromId; }
    int toId() const { return m_toId; }

    void updatePosition();

private:
    int m_fromId;
    int m_toId;
    GraphicsShapeItem *m_fromItem;
    GraphicsShapeItem *m_toItem;
};
