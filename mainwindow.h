#pragma once
#include <QMainWindow>

class Database;
class ShapeItem;
class QGraphicsScene;
class QGraphicsView;
class QSqlTableModel;
class QTableView;
class QComboBox;
class QSpinBox;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(Database& db, QWidget* parent = nullptr);
private:
    void addShape();
    void linkSelected();
    void deleteSelected();
    void removeFromScene(int id);
    void applyFilter();
    void resetFilter();
    void loadFromDb();
    ShapeItem* itemById(int id) const;

    Database&       m_db;
    QGraphicsScene* m_scene;
    QGraphicsView*  m_view;
    QSqlTableModel* m_model;
    QTableView*     m_table;
    QComboBox *m_type, *m_fType;
    QSpinBox  *m_w, *m_h, *m_sides;
    QSpinBox  *m_idMin, *m_idMax, *m_cntMin, *m_cntMax;
};