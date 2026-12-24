#include <QApplication>
#include <QMainWindow>
#include <QTableView>
#include <QSqlQueryModel>
#include <QSqlQuery>
#include <QSqlError>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLineEdit>
#include <QInputDialog>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QDialog>
#include <utility>
#include "databasemanager.h"

class Window : public QMainWindow {
    QTableView* t; QSqlQueryModel* m; QLineEdit* search;

    void refresh() {
        QString s = search->text().replace("'", "''");
        QString sql =
            "SELECT evidence_id, registration_number, discovered_at, case_number, "
            "type_name, description, quantity, unit, storage_name, holder_name, status "
            "FROM v_evidence_summary "
            "WHERE registration_number LIKE '%" + s + "%' "
            "   OR description LIKE '%" + s + "%' "
            "   OR case_number LIKE '%" + s + "%' "
            "ORDER BY discovered_at DESC";
        m->setQuery(sql, DatabaseManager::instance().database());
        if (m->lastError().isValid()) { QMessageBox::warning(this, "SQL", m->lastError().text()); return; }
        QStringList h = { "ID","Рег. номер","Дата обнаружения","Дело","Тип",
                         "Описание","Кол-во","Ед.","Место хранения","Хранитель","Статус" };
        for (int i = 0;i < h.size();++i) m->setHeaderData(i, Qt::Horizontal, h[i]);
    }
    int id() { auto x = t->currentIndex(); return x.isValid() ? m->data(m->index(x.row(), 0)).toInt() : -1; }

    void showHistory() {
        int n = id(); if (n < 0) { QMessageBox::warning(this, "Выбор", "Выберите вещдок");return; }
        QDialog dlg(this); dlg.setWindowTitle("Цепочка сохранности"); dlg.resize(700, 300);
        auto* lay = new QVBoxLayout(&dlg); auto* tv = new QTableView; auto* hm = new QSqlQueryModel(&dlg);
        hm->setQuery("SELECT ct.transferred_at, COALESCE(pf.full_name,'—'), pt.full_name, ct.reason, ct.comment "
            "FROM custody_transfers ct "
            "LEFT JOIN personnel pf ON ct.from_person_id=pf.person_id "
            "JOIN personnel pt ON ct.to_person_id=pt.person_id "
            "WHERE ct.evidence_id=" + QString::number(n) + " ORDER BY ct.transferred_at",
            DatabaseManager::instance().database());
        hm->setHeaderData(0, Qt::Horizontal, "Дата"); hm->setHeaderData(1, Qt::Horizontal, "От кого");
        hm->setHeaderData(2, Qt::Horizontal, "Кому"); hm->setHeaderData(3, Qt::Horizontal, "Основание");
        hm->setHeaderData(4, Qt::Horizontal, "Комментарий");
        tv->setModel(hm); lay->addWidget(tv); dlg.exec();
    }
public:
    Window() {
        setWindowTitle("АРМ регистратора цепочки сохранности вещественных доказательств");
        resize(1100, 600);
        auto* w = new QWidget; auto* v = new QVBoxLayout(w); auto* h = new QHBoxLayout;
        search = new QLineEdit; search->setPlaceholderText("Поиск по рег. номеру, делу или описанию");
        auto* b = new QPushButton("Передать"); auto* hist = new QPushButton("История"); auto* e = new QPushButton("Экспорт CSV");
        h->addWidget(search); h->addWidget(b); h->addWidget(hist); h->addWidget(e);
        t = new QTableView; m = new QSqlQueryModel(this); t->setModel(m);
        t->setSelectionBehavior(QAbstractItemView::SelectRows);
        v->addLayout(h); v->addWidget(t); setCentralWidget(w);
        connect(search, &QLineEdit::textChanged, this, [this] {refresh();});
        connect(hist, &QPushButton::clicked, this, [this] {showHistory();});
        connect(b, &QPushButton::clicked, this, [this] {
            int n = id(); if (n < 0) { QMessageBox::warning(this, "Выбор", "Выберите вещдок");return; }
            QSqlQuery pq(DatabaseManager::instance().database());
            pq.exec("SELECT full_name FROM personnel WHERE active=1 ORDER BY full_name");
            QStringList names; while (pq.next()) names << pq.value(0).toString();
            if (names.isEmpty()) { QMessageBox::warning(this, "Нет данных", "Нет сотрудников");return; }
            bool ok;
            QString to = QInputDialog::getItem(this, "Получатель", "Кому передано:", names, 0, false, &ok); if (!ok)return;
            QStringList st = { "На хранении","На экспертизе","Возвращено с экспертизы",
                            "Приобщено к делу","Уничтожено","Возвращено владельцу" };
            QString ns = QInputDialog::getItem(this, "Статус", "Новый статус:", st, 0, false, &ok); if (!ok)return;
            QString reason = QInputDialog::getText(this, "Основание", "Основание передачи:");
            QString c = QInputDialog::getText(this, "Комментарий", "Комментарий:");
            QString err;
            if (!DatabaseManager::instance().transferEvidence(n, to, ns, reason, c, err))
                QMessageBox::critical(this, "Ошибка", err);
            refresh();
            });
        connect(e, &QPushButton::clicked, this, [this] {
            QString p = QFileDialog::getSaveFileName(this, "Сохранить CSV", "evidence.csv", "CSV (*.csv)");
            if (p.isEmpty())return;
            QFile f(p); if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { QMessageBox::critical(this, "Ошибка", "Не удалось открыть файл");return; }
            QTextStream o(&f); o.setEncoding(QStringConverter::Utf8); o.setGenerateByteOrderMark(true);
            QSqlQuery q("SELECT registration_number, discovered_at, case_number, type_name, description, "
                "quantity, unit, storage_name, holder_name, status FROM v_evidence_summary",
                DatabaseManager::instance().database());
            o << "Рег. номер;Дата;Дело;Тип;Описание;Кол-во;Ед.;Место;Хранитель;Статус\n";
            while (q.next()) { for (int i = 0;i < 10;i++) { if (i)o << ";"; o << q.value(i).toString(); } o << "\n"; }
            });
        refresh();
    }
};

int main(int argc, char** argv) {
    QApplication a(argc, argv); QString err;
    if (!DatabaseManager::instance().open("evidence.db", err)) { QMessageBox::critical(nullptr, "SQLite", err); return 1; }
    Window w; w.show(); return a.exec();
}