#include "GraphicsItems.h"

#include <QBrush>
#include <QFont>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QPen>

GraphicsShapeItem::GraphicsShapeItem(const ShapeData &data, MovedCallback onMoved, QGraphicsItem *parent)
    : QGraphicsItem(parent)
    , m_id(data.id)
    , m_kind(data.kind)
    , m_width(data.width)
    , m_height(data.height)
    , m_onMoved(std::move(onMoved)) {
    setPos(data.pos);
    setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
    setZValue(2);

    if (m_kind == ShapeKind::Polygon) {
        m_polygon = ShapeData::makeRegularPolygon(data.sides, m_width * 0.5, m_height * 0.5);
    }
}

void GraphicsShapeItem::addLink(GraphicsLinkItem *link) {
    if (link && !m_links.contains(link)) {
        m_links.append(link);
    }
}

void GraphicsShapeItem::removeLink(GraphicsLinkItem *link) {
    m_links.removeAll(link);
}

void GraphicsShapeItem::updateLinks() {
    for (GraphicsLinkItem *link : m_links) {
        if (link) {
            link->updatePosition();
        }
    }
}

QRectF GraphicsShapeItem::boundingRect() const {
    const double hw = m_width * 0.5 + 4.0;
    const double hh = m_height * 0.5 + 4.0;
    return QRectF(-hw, -hh, hw * 2.0, hh * 2.0);
}

void GraphicsShapeItem::paint(QPainter *painter,
                              const QStyleOptionGraphicsItem *option,
                              QWidget *widget) {
    Q_UNUSED(option);
    Q_UNUSED(widget);

    painter->setRenderHint(QPainter::Antialiasing, true);

    const bool selected = isSelected();
    QColor fillColor;
    QColor borderColor;
    switch (m_kind) {
    case ShapeKind::Ellipse:
        fillColor = QColor(235, 145, 110, 210);
        borderColor = QColor(150, 55, 25);
        break;
    case ShapeKind::Rectangle:
        fillColor = QColor(115, 175, 235, 210);
        borderColor = QColor(30, 80, 140);
        break;
    case ShapeKind::Polygon:
        fillColor = QColor(135, 210, 155, 210);
        borderColor = QColor(35, 115, 60);
        break;
    }

    if (selected) {
        borderColor = QColor(210, 40, 40);
    }

    painter->setBrush(fillColor);
    painter->setPen(QPen(borderColor, selected ? 2.8 : 2.0));

    const QRectF rect(-m_width * 0.5, -m_height * 0.5, m_width, m_height);
    if (m_kind == ShapeKind::Ellipse) {
        painter->drawEllipse(rect);
    } else if (m_kind == ShapeKind::Rectangle) {
        painter->drawRect(rect);
    } else {
        painter->drawPolygon(m_polygon);
    }

    painter->setPen(Qt::black);
    QFont f = painter->font();
    f.setBold(true);
    painter->setFont(f);
    painter->drawText(rect, Qt::AlignCenter, QStringLiteral("#%1").arg(m_id));
}

QVariant GraphicsShapeItem::itemChange(GraphicsItemChange change, const QVariant &value) {
    if (change == ItemPositionHasChanged) {
        updateLinks();
    }
    return QGraphicsItem::itemChange(change, value);
}

void GraphicsShapeItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event) {
    QGraphicsItem::mouseReleaseEvent(event);
    if (m_onMoved) {
        m_onMoved(m_id, pos());
    }
}

GraphicsLinkItem::GraphicsLinkItem(int fromId,
                                 int toId,
                                 GraphicsShapeItem *fromItem,
                                 GraphicsShapeItem *toItem,
                                 QGraphicsItem *parent)
    : QGraphicsLineItem(parent)
    , m_fromId(fromId)
    , m_toId(toId)
    , m_fromItem(fromItem)
    , m_toItem(toItem) {
    setZValue(1);
    setPen(QPen(QColor(70, 75, 85), 2.0));
    if (m_fromItem) m_fromItem->addLink(this);
    if (m_toItem) m_toItem->addLink(this);
    updatePosition();
}

void GraphicsLinkItem::updatePosition() {
    if (!m_fromItem || !m_toItem) return;
    setLine(QLineF(m_fromItem->centerScenePos(), m_toItem->centerScenePos()));
}
