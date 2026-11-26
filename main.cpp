#include "mainwindow.h"
#include "database.h"
#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    Database db;
    if (!db.open(QCoreApplication::applicationDirPath() + "/shapegraph.db"))
        return 1;
    MainWindow w(db);
    w.show();
    return a.exec();
}