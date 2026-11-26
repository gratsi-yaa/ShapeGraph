#include "countdelegate.h"
#include <QPainter>
#include <QApplication>
#include <QStyle>
#include <QtMath>

void CountDelegate::paint(QPainter* p, const QStyleOptionViewItem& o,
                          const QModelIndex& i) const {
    QStyleOptionViewItem opt = o;
    initStyleOption(&opt, i);
    opt.text.clear();                                  // seulement les icônes
    QStyle* st = opt.widget ? opt.widget->style() : QApplication::style();
    st->drawControl(QStyle::CE_ItemViewItem, &opt, p, opt.widget);

    const int n = i.data().toInt();
    int k;                                             // правила из задания
    if (n >= 1 && n <= 3)       k = 1;
    else if (n >= 4 && n <= 10) k = 2;
    else if (n > 10)            k = 3;
    else                        k = 0;

    const QString type = i.model()->index(i.row(), 1).data().toString();
    const int s = opt.rect.height() - 8;

    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(QPen(Qt::black, 1.5));
    p->setBrush(QColor(173, 216, 230));
    for (int j = 0; j < k; ++j) {
        const QRect r(opt.rect.left() + 6 + j * (s + 6), opt.rect.top() + 4, s, s);
        if (type == "ellipse") {
            p->drawEllipse(r);
        } else if (type == "rectangle") {
            p->drawRect(r);
        } else {
            QPolygonF poly;
            for (int v = 0; v < 6; ++v) {
                const double a = -M_PI/2 + 2*M_PI*v/6;
                poly << QPointF(r.center().x() + s/2.0*qCos(a),
                                r.center().y() + s/2.0*qSin(a));
            }
            p->drawPolygon(poly);
        }
    }
    p->restore();
}

QSize CountDelegate::sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const {
    return QSize(130, 30);
}