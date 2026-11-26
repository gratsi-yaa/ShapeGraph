#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

bool Database::open(const QString& path) {
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(path);
    if (!m_db.open()) {
        qCritical() << "Ouverture impossible:" << m_db.lastError().text();
        return false;
    }
    QSqlQuery q(m_db);
    q.exec("PRAGMA foreign_keys = ON");   // indispensable pour ON DELETE CASCADE
    return createSchema();
}

bool Database::createSchema() {
    QSqlQuery q(m_db);
    const QStringList stmts = {
        "CREATE TABLE IF NOT EXISTS shapes("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"           // идентификатор
        " type TEXT NOT NULL CHECK(type IN ('ellipse','rectangle','polygon')),"
        " linked_ids TEXT NOT NULL DEFAULT '',"            // связанные фигуры
        " type_count INTEGER NOT NULL DEFAULT 1,"          // количество фигур типа
        " x REAL, y REAL, w REAL, h REAL, sides INTEGER)",

        "CREATE TABLE IF NOT EXISTS links("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " a INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE,"
        " b INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE,"
        " UNIQUE(a,b), CHECK(a<>b))"
    };
    for (const QString& s : stmts)
        if (!q.exec(s)) { qCritical() << q.lastError().text(); return false; }
    return true;
}

void Database::refreshDerived() {
    QSqlQuery q(m_db);
    q.exec("UPDATE shapes SET type_count = "
           "(SELECT COUNT(*) FROM shapes t WHERE t.type = shapes.type)");
    q.exec("UPDATE shapes SET linked_ids = COALESCE(("
           "SELECT group_concat(CASE WHEN l.a = shapes.id THEN l.b ELSE l.a END, ', ') "
           "FROM links l WHERE l.a = shapes.id OR l.b = shapes.id), '')");
}

int Database::addShape(const QString& type, double x, double y,
                       double w, double h, int sides) {
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO shapes(type,x,y,w,h,sides) VALUES(?,?,?,?,?,?)");
    q.addBindValue(type); q.addBindValue(x); q.addBindValue(y);
    q.addBindValue(w);    q.addBindValue(h); q.addBindValue(sides);
    if (!q.exec()) { qWarning() << q.lastError().text(); return -1; }
    int id = q.lastInsertId().toInt();
    refreshDerived();
    return id;
}

bool Database::addLink(int a, int b) {
    if (a == b) return false;
    if (a > b) std::swap(a, b);               // évite les doublons (1,2)/(2,1)
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO links(a,b) VALUES(?,?)");
    q.addBindValue(a); q.addBindValue(b);
    if (!q.exec()) { qWarning() << q.lastError().text(); return false; }
    refreshDerived();
    return true;
}

bool Database::removeShape(int id) {
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM shapes WHERE id = ?");   // les liens partent par CASCADE
    q.addBindValue(id);
    bool ok = q.exec();
    if (ok) refreshDerived();
    return ok;
}