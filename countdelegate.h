#pragma once
#include <QStyledItemDelegate>

// Делегат: число фигур типа -> 1, 2 или 3 значка фигуры
class CountDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* p, const QStyleOptionViewItem& o,
               const QModelIndex& i) const override;
    QSize sizeHint(const QStyleOptionViewItem& o,
                   const QModelIndex& i) const override;
};