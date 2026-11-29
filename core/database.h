#ifndef DATABASE_H
#define DATABASE_H

#include <QList>
#include <QSqlDatabase>
#include <QString>

struct UsageRecord {
    int id = -1;
    QString date;
    QString appName;
    QString windowTitle;
    QString appPath;
    QString trackedAt;//记录被跟踪的时间，格式为"yyyy-MM-dd HH:mm:ss"
    int durationSeconds = 0;
};

class Database
{
public:
    Database();
    ~Database();

    bool init();

    bool addRecord(const QString &date,
                   const QString &appName,
                   const QString &windowTitle,
                   const QString &appPath,
                   int durationSeconds,
                   const QString &trackedAt);

    QList<UsageRecord> queryToday() const;
    QList<UsageRecord> queryWeekly() const;
    QList<UsageRecord> queryPreviousWeek() const;

private:
    bool ensureTable();
    QList<UsageRecord> querySinceDate(const QString &startDate) const;
    QSqlDatabase m_db;
};

#endif // DATABASE_H
