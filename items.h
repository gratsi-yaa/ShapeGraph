#pragma once
#include <QGraphicsPathItem>
#include <QGraphicsLineItem>
#include <QList>
#include <QString>

class LinkItem;

// Фигура на сцене
class ShapeItem : public QGraphicsPathItem {
public:
    ShapeItem(int id, const QString& type, double w, double h, int sides);
    int id() const { return m_id; }
    void addLink(LinkItem* l)    { m_links.append(l); }
    void removeLink(LinkItem* l) { m_links.removeAll(l); }
    const QList<LinkItem*>& links() const { return m_links; }
protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* e) override;
private:
    int m_id;
    QList<LinkItem*> m_links;
};

// Связь (линия) между двумя фигурами
class LinkItem : public QGraphicsLineItem {
public:
    LinkItem(ShapeItem* a, ShapeItem* b);
    ShapeItem* a() const { return m_a; }
    ShapeItem* b() const { return m_b; }
    void updatePosition();
private:
    ShapeItem *m_a, *m_b;
};