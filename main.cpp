#include "database.h"
#include <QCoreApplication>
#include <QDebug>

int main(int argc, char *argv[]) {
    QCoreApplication a(argc, argv);
    Database db;
    if (!db.open(QCoreApplication::applicationDirPath() + "/shapegraph.db")) return 1;
    int x = db.addShape("ellipse", 0, 0, 80, 50, 0);
    int y = db.addShape("rectangle", 100, 0, 60, 60, 0);
    db.addLink(x, y);
    qDebug() << "OK" << x << y;
    return 0;
}