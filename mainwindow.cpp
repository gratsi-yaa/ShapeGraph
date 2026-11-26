#include "mainwindow.h"
#include "database.h"
#include "items.h"
#include "countdelegate.h"

#include <QGraphicsScene>
#include <QGraphicsView>
#include <QSqlTableModel>
#include <QSqlQuery>
#include <QTableView>
#include <QHeaderView>
#include <QComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QGroupBox>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QMessageBox>
#include <QShortcut>
#include <QRandomGenerator>
#include <QSet>

MainWindow::MainWindow(Database& db, QWidget* parent)
    : QMainWindow(parent), m_db(db)
{
    setWindowTitle(QStringLiteral("ShapeGraph — фигуры и связи"));
    resize(1300, 760);

    // ---- Графическая сцена ----
    m_scene = new QGraphicsScene(0, 0, 800, 600, this);
    m_view  = new QGraphicsView(m_scene);
    m_view->setRenderHint(QPainter::Antialiasing);

    // ---- Элементы управления: создание фигуры ----
    m_type = new QComboBox;
    m_type->addItems({"ellipse", "rectangle", "polygon"});
    m_w = new QSpinBox; m_w->setRange(20, 300); m_w->setValue(80);
    m_h = new QSpinBox; m_h->setRange(20, 300); m_h->setValue(60);
    m_sides = new QSpinBox; m_sides->setRange(3, 12); m_sides->setValue(5);

    auto* addBtn  = new QPushButton(QStringLiteral("Добавить фигуру"));
    auto* linkBtn = new QPushButton(QStringLiteral("Связать две выделенные фигуры"));
    auto* delBtn  = new QPushButton(QStringLiteral("Удалить выбранную фигуру"));

    auto* createBox = new QGroupBox(QStringLiteral("Новая фигура"));
    auto* cf = new QFormLayout(createBox);
    cf->addRow(QStringLiteral("Тип:"), m_type);
    cf->addRow(QStringLiteral("Ширина:"), m_w);
    cf->addRow(QStringLiteral("Высота:"), m_h);
    cf->addRow(QStringLiteral("Число сторон (многоугольник):"), m_sides);
    cf->addRow(addBtn);

    // ---- Фильтры ----
    m_fType = new QComboBox;
    m_fType->addItems({QStringLiteral("Все"), "ellipse", "rectangle", "polygon"});
    m_idMin  = new QSpinBox; m_idMin->setRange(0, 999999);
    m_idMax  = new QSpinBox; m_idMax->setRange(0, 999999);
    m_cntMin = new QSpinBox; m_cntMin->setRange(0, 999999);
    m_cntMax = new QSpinBox; m_cntMax->setRange(0, 999999);
    auto* applyBtn = new QPushButton(QStringLiteral("Применить"));
    auto* resetBtn = new QPushButton(QStringLiteral("Сбросить"));

    auto* filterBox = new QGroupBox(QStringLiteral("Фильтры (только отображение)"));
    auto* ff = new QFormLayout(filterBox);
    ff->addRow(QStringLiteral("Тип фигуры:"), m_fType);
    ff->addRow(QStringLiteral("№ фигуры от:"), m_idMin);
    ff->addRow(QStringLiteral("№ фигуры до:"), m_idMax);
    ff->addRow(QStringLiteral("Количество фигур от:"), m_cntMin);
    ff->addRow(QStringLiteral("Количество фигур до:"), m_cntMax);
    auto* fb = new QHBoxLayout;
    fb->addWidget(applyBtn); fb->addWidget(resetBtn);
    ff->addRow(fb);

    // ---- Модель QSqlTableModel и QTableView ----
    m_model = new QSqlTableModel(this);
    m_model->setTable("shapes");
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setSort(0, Qt::AscendingOrder);
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("№ фигуры"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("Тип фигуры"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("Связана с (№)"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("Количество фигур типа"));
    m_model->select();

    m_table = new QTableView;
    m_table->setModel(m_model);
    for (int c = 4; c <= 8; ++c) m_table->setColumnHidden(c, true);   // x,y,w,h,sides
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setDefaultSectionSize(30);
    m_table->setItemDelegateForColumn(3, new CountDelegate(m_table));

    // ---- Компоновка ----
    auto* right = new QWidget;
    auto* rl = new QVBoxLayout(right);
    rl->addWidget(createBox);
    rl->addWidget(linkBtn);
    rl->addWidget(delBtn);
    rl->addWidget(filterBox);
    rl->addWidget(m_table, 1);

    auto* split = new QSplitter;
    split->addWidget(m_view);
    split->addWidget(right);
    split->setStretchFactor(0, 3);
    split->setStretchFactor(1, 2);
    setCentralWidget(split);

    // ---- Сигналы ----
    connect(addBtn,   &QPushButton::clicked, this, &MainWindow::addShape);
    connect(linkBtn,  &QPushButton::clicked, this, &MainWindow::linkSelected);
    connect(delBtn,   &QPushButton::clicked, this, &MainWindow::deleteSelected);
    connect(applyBtn, &QPushButton::clicked, this, &MainWindow::applyFilter);
    connect(resetBtn, &QPushButton::clicked, this, &MainWindow::resetFilter);
    new QShortcut(QKeySequence::Delete, this, [this]{ deleteSelected(); });

    resetFilter();
    loadFromDb();
}

ShapeItem* MainWindow::itemById(int id) const {
    for (QGraphicsItem* g : m_scene->items())
        if (auto* s = dynamic_cast<ShapeItem*>(g))
            if (s->id() == id) return s;
    return nullptr;
}

void MainWindow::loadFromDb() {
    QSqlQuery q("SELECT id,type,x,y,w,h,sides FROM shapes");
    while (q.next()) {
        auto* it = new ShapeItem(q.value(0).toInt(), q.value(1).toString(),
                                 q.value(4).toDouble(), q.value(5).toDouble(),
                                 q.value(6).toInt());
        it->setPos(q.value(2).toDouble(), q.value(3).toDouble());
        m_scene->addItem(it);
    }
    QSqlQuery l("SELECT a,b FROM links");
    while (l.next()) {
        ShapeItem* a = itemById(l.value(0).toInt());
        ShapeItem* b = itemById(l.value(1).toInt());
        if (a && b) m_scene->addItem(new LinkItem(a, b));
    }
}

void MainWindow::addShape() {
    const QString t = m_type->currentText();
    const double x = QRandomGenerator::global()->bounded(60, 740);
    const double y = QRandomGenerator::global()->bounded(60, 540);
    const int id = m_db.addShape(t, x, y, m_w->value(), m_h->value(), m_sides->value());
    if (id < 0) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             QStringLiteral("Не удалось сохранить фигуру в базе."));
        return;
    }
    auto* it = new ShapeItem(id, t, m_w->value(), m_h->value(), m_sides->value());
    it->setPos(x, y);
    m_scene->addItem(it);
    m_model->select();
}

void MainWindow::linkSelected() {
    QList<ShapeItem*> sel;
    for (QGraphicsItem* g : m_scene->selectedItems())
        if (auto* s = dynamic_cast<ShapeItem*>(g)) sel << s;
    if (sel.size() != 2) {
        QMessageBox::information(this, QStringLiteral("Связь"),
                                 QStringLiteral("Выделите на сцене ровно две фигуры (Ctrl + клик)."));
        return;
    }
    for (LinkItem* l : sel[0]->links())
        if (l->a() == sel[1] || l->b() == sel[1]) {
            QMessageBox::information(this, QStringLiteral("Связь"),
                                     QStringLiteral("Эти фигуры уже связаны."));
            return;
        }
    if (!m_db.addLink(sel[0]->id(), sel[1]->id())) return;
    m_scene->addItem(new LinkItem(sel[0], sel[1]));
    m_model->select();
}

void MainWindow::removeFromScene(int id) {
    ShapeItem* it = itemById(id);
    if (!it) return;
    const QList<LinkItem*> links = it->links();          // копия списка
    for (LinkItem* l : links) {                          // удаляем линии связей
        ShapeItem* other = (l->a() == it) ? l->b() : l->a();
        other->removeLink(l);
        m_scene->removeItem(l);
        delete l;
    }
    m_scene->removeItem(it);
    delete it;
}

void MainWindow::deleteSelected() {
    QSet<int> ids;
    for (const QModelIndex& idx : m_table->selectionModel()->selectedRows(0))
        ids << idx.data().toInt();                       // из таблицы
    for (QGraphicsItem* g : m_scene->selectedItems())
        if (auto* s = dynamic_cast<ShapeItem*>(g)) ids << s->id();   // со сцены
    if (ids.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Удаление"),
                                 QStringLiteral("Выберите фигуру в таблице или на сцене."));
        return;
    }
    for (int id : ids) {
        removeFromScene(id);       // фигура и её линии исчезают со сцены
        m_db.removeShape(id);      // из базы; связи удаляются каскадом
    }
    m_model->select();             // модель обновляется
}

void MainWindow::applyFilter() {
    QStringList c;
    c << QString("id BETWEEN %1 AND %2").arg(m_idMin->value()).arg(m_idMax->value());
    c << QString("type_count BETWEEN %1 AND %2").arg(m_cntMin->value()).arg(m_cntMax->value());
    if (m_fType->currentIndex() > 0)
        c << QString("type = '%1'").arg(m_fType->currentText());
    m_model->setFilter(c.join(" AND "));   // меняется только отображение
}

void MainWindow::resetFilter() {
    m_fType->setCurrentIndex(0);
    m_idMin->setValue(0);  m_idMax->setValue(999999);
    m_cntMin->setValue(0); m_cntMax->setValue(999999);
    m_model->setFilter(QString());
}