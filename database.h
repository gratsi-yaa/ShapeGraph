#pragma once
#include <QString>
#include <QSqlDatabase>

class Database {
public:
    bool open(const QString& path);
    int  addShape(const QString& type, double x, double y,
                 double w, double h, int sides);
    bool addLink(int a, int b);
    bool removeShape(int id);
private:
    bool createSchema();
    void refreshDerived();   // recalcule linked_ids et type_count
    QSqlDatabase m_db;
};