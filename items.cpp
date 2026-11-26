#include "items.h"
#include <QPainterPath>
#include <QPolygonF>
#include <QPen>
#include <QtMath>
#include <QSqlQuery>
#include <QGraphicsSceneMouseEvent>

ShapeItem::ShapeItem(int id, const QString& type, double w, double h, int sides)
    : m_id(id)
{
    QPainterPath p;
    if (type == "ellipse") {
        p.addEllipse(QRectF(-w/2, -h/2, w, h));
    } else if (type == "rectangle") {
        p.addRect(QRectF(-w/2, -h/2, w, h));
    } else {                                   // polygon
        const int n = qMax(3, sides);
        QPolygonF poly;
        for (int i = 0; i < n; ++i) {
            const double a = -M_PI/2 + 2*M_PI*i/n;
            poly << QPointF(w/2*qCos(a), h/2*qSin(a));
        }
        p.addPolygon(poly);
        p.closeSubpath();
    }
    setPath(p);
    setBrush(QColor(173, 216, 230));
    setPen(QPen(Qt::black, 2));
    setZValue(1);
    setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
}

QVariant ShapeItem::itemChange(GraphicsItemChange change, const QVariant& value) {
    if (change == ItemPositionHasChanged)
        for (LinkItem* l : m_links) l->updatePosition();   // связи следуют за фигурой
    return QGraphicsPathItem::itemChange(change, value);
}

void ShapeItem::mouseReleaseEvent(QGraphicsSceneMouseEvent* e) {
    QGraphicsPathItem::mouseReleaseEvent(e);
    QSqlQuery q;                                            // сохраняем новую позицию
    q.prepare("UPDATE shapes SET x=?, y=? WHERE id=?");
    q.addBindValue(pos().x());
    q.addBindValue(pos().y());
    q.addBindValue(m_id);
    q.exec();
}

LinkItem::LinkItem(ShapeItem* a, ShapeItem* b) : m_a(a), m_b(b) {
    setPen(QPen(Qt::darkRed, 2));
    setZValue(0);
    a->addLink(this);
    b->addLink(this);
    updatePosition();
}

void LinkItem::updatePosition() {
    setLine(QLineF(m_a->pos(), m_b->pos()));
}