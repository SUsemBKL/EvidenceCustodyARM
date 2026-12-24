#include "databasemanager.h"
#include <QSqlQuery>
#include <QSqlError>

DatabaseManager& DatabaseManager::instance() { static DatabaseManager x; return x; }
QSqlDatabase DatabaseManager::database() const { return db; }

bool DatabaseManager::open(const QString& path, QString& e) {
    if (QSqlDatabase::contains("evidence")) db = QSqlDatabase::database("evidence");
    else { db = QSqlDatabase::addDatabase("QSQLITE", "evidence"); db.setDatabaseName(path); }
    if (!db.open()) { e = db.lastError().text(); return false; }
    QSqlQuery q(db);
    if (!q.exec("PRAGMA foreign_keys=ON")) { e = q.lastError().text(); return false; }
    return true;
}

bool DatabaseManager::transferEvidence(int evidenceId, const QString& toPersonName,
    const QString& newStatus, const QString& reason,
    const QString& comment, QString& e) {
    if (!db.transaction()) { e = db.lastError().text(); return false; }
    QSqlQuery old(db);
    old.prepare("SELECT status, current_holder_id FROM evidence_items WHERE evidence_id=?");
    old.addBindValue(evidenceId);
    if (!old.exec() || !old.next()) { e = "Вещдок не найден"; db.rollback(); return false; }
    QString prev = old.value(0).toString();
    int fromHolder = old.value(1).isNull() ? -1 : old.value(1).toInt();
    QSqlQuery p(db);
    p.prepare("SELECT person_id FROM personnel WHERE full_name=?");
    p.addBindValue(toPersonName);
    if (!p.exec() || !p.next()) { e = "Сотрудник не найден"; db.rollback(); return false; }
    int toHolder = p.value(0).toInt();
    QSqlQuery u(db);
    u.prepare("UPDATE evidence_items SET status=?, current_holder_id=?, updated_at=datetime('now') WHERE evidence_id=?");
    u.addBindValue(newStatus); u.addBindValue(toHolder); u.addBindValue(evidenceId);
    if (!u.exec()) { e = u.lastError().text(); db.rollback(); return false; }
    QSqlQuery tr(db);
    tr.prepare("INSERT INTO custody_transfers(evidence_id,from_person_id,to_person_id,reason,comment) VALUES(?,?,?,?,?)");
    tr.addBindValue(evidenceId);
    tr.addBindValue(fromHolder < 0 ? QVariant() : QVariant(fromHolder));
    tr.addBindValue(toHolder); tr.addBindValue(reason); tr.addBindValue(comment);
    if (!tr.exec()) { e = tr.lastError().text(); db.rollback(); return false; }
    QSqlQuery l(db);
    l.prepare("INSERT INTO audit_log(evidence_id,action_type,old_value,new_value,performed_by,comment) VALUES(?,?,?,?,?,?)");
    l.addBindValue(evidenceId); l.addBindValue("Передача"); l.addBindValue(prev);
    l.addBindValue(newStatus); l.addBindValue(toPersonName); l.addBindValue(comment);
    if (!l.exec() || !db.commit()) { e = l.lastError().text(); db.rollback(); return false; }
    return true;
}

bool DatabaseManager::registerEvidence(int caseId, int typeId, int storageId, int holderId,
    const QString& regNum, const QString& desc,
    double quantity, const QString& unit,
    const QString& seal, QString& e) {
    if (!db.transaction()) { e = db.lastError().text(); return false; }
    QSqlQuery q(db);
    q.prepare("INSERT INTO evidence_items(case_id,type_id,storage_id,current_holder_id,"
        "registration_number,description,quantity,unit,seal_number,status) "
        "VALUES(?,?,?,?,?,?,?,?,?, 'Зарегистрировано')");
    q.addBindValue(caseId); q.addBindValue(typeId); q.addBindValue(storageId);
    q.addBindValue(holderId < 0 ? QVariant() : QVariant(holderId));
    q.addBindValue(regNum); q.addBindValue(desc); q.addBindValue(quantity);
    q.addBindValue(unit); q.addBindValue(seal);
    if (!q.exec()) { e = q.lastError().text(); db.rollback(); return false; }
    int id = q.lastInsertId().toInt();
    QSqlQuery l(db);
    l.prepare("INSERT INTO audit_log(evidence_id,action_type,new_value,performed_by,comment) VALUES(?,?,?,?,?)");
    l.addBindValue(id); l.addBindValue("Регистрация"); l.addBindValue(regNum);
    l.addBindValue("система"); l.addBindValue("Создана карточка");
    if (!l.exec() || !db.commit()) { e = l.lastError().text(); db.rollback(); return false; }
    return true;
}