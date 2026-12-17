#include "ShapeCountDelegate.h"
#include "ShapeTypes.h"

#include <QPainter>
#include <QPolygonF>
#include <QtMath>

ShapeCountDelegate::ShapeCountDelegate(QObject *parent)
    : QStyledItemDelegate(parent) {}

void ShapeCountDelegate::paint(QPainter *painter,
                               const QStyleOptionViewItem &option,
                               const QModelIndex &index) const {
    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    if (opt.state & QStyle::State_Selected) {
        painter->fillRect(opt.rect, opt.palette.highlight());
    } else {
        painter->fillRect(opt.rect, opt.palette.base());
    }

    const int count = index.data(Qt::DisplayRole).toInt();
    int iconsToDraw = 0;
    if (count >= 1 && count <= 3) {
        iconsToDraw = 1;
    } else if (count >= 4 && count <= 10) {
        iconsToDraw = 2;
    } else if (count > 10) {
        iconsToDraw = 3;
    }

    const QModelIndex typeIdx = index.sibling(index.row(), 1);
    const ShapeKind kind = ShapeData::kindFromString(typeIdx.data(Qt::DisplayRole).toString());

    const int padX = 6;
    const int padY = 5;
    const int gap = 5;
    const int availH = qMax(10, opt.rect.height() - 2 * padY);
    const int iconSize = qMin(availH, 18);

    const QPen pen(QColor(35, 65, 115), 1.6);
    const QBrush brush(QColor(110, 165, 235, 190));
    painter->setPen(pen);
    painter->setBrush(brush);

    int x = opt.rect.left() + padX;
    const int y = opt.rect.top() + (opt.rect.height() - iconSize) / 2;

    for (int i = 0; i < iconsToDraw; ++i) {
        if (x + iconSize > opt.rect.right() - padX) {
            break;
        }
        const QRectF r(x, y, iconSize, iconSize);
        if (kind == ShapeKind::Ellipse) {
            painter->drawEllipse(r);
        } else if (kind == ShapeKind::Rectangle) {
            painter->drawRect(r);
        } else {
            const QPolygonF poly = ShapeData::makeRegularPolygon(5, iconSize * 0.48, iconSize * 0.48);
            painter->drawPolygon(poly.translated(r.center()));
        }
        x += iconSize + gap;
    }

    painter->setPen((opt.state & QStyle::State_Selected)
                        ? opt.palette.highlightedText().color()
                        : opt.palette.text().color());
    const QRect textRect(x + 4, opt.rect.top(), qMax(0, opt.rect.right() - x - 6), opt.rect.height());
    painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, QString::number(count));

    painter->restore();
}

QSize ShapeCountDelegate::sizeHint(const QStyleOptionViewItem &option,
                                   const QModelIndex &index) const {
    QSize s = QStyledItemDelegate::sizeHint(option, index);
    s.setHeight(qMax(s.height(), 28));
    s.setWidth(qMax(s.width(), 110));
    return s;
}
