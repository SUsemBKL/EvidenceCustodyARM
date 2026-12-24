#pragma once
#include <QSqlDatabase>
#include <QString>
class DatabaseManager {
public:
    static DatabaseManager& instance();
    bool open(const QString& path, QString& e);
    QSqlDatabase database() const;
    bool transferEvidence(int evidenceId, const QString& toPersonName,
                          const QString& newStatus, const QString& reason,
                          const QString& comment, QString& e);
    bool registerEvidence(int caseId,int typeId,int storageId,int holderId,
                          const QString& regNum,const QString& desc,
                          double quantity,const QString& unit,
                          const QString& seal,QString& e);
private:
    QSqlDatabase db;
};