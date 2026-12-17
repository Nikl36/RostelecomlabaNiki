#pragma once

#include <QStyledItemDelegate>

class ShapeCountDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    explicit ShapeCountDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter,
               const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;

    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;
};
