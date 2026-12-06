#include "database.h"

#include <QDate>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

namespace {

constexpr auto kConnectionName = "screentime_main";

// 当前数据库目录：%LOCALAPPDATA%/ScreenTime
QString dataDirectory()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);//%APPDATA%
    return QDir(base).absoluteFilePath(QStringLiteral("ScreenTime"));
}

// 当前数据库文件：%LOCALAPPDATA%/ScreenTime/screen_time.db
QString databasePath()
{
    return QDir(dataDirectory()).absoluteFilePath(QStringLiteral("screen_time.db"));
}

// 1.0 版本的数据库目录：%APPDATA%/ScreenTime/ScreenTime
QString legacyDatabasePath()
{
    const QString legacyDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(legacyDir).absoluteFilePath(QStringLiteral("screen_time.db"));
}

// 只在目标库不存在（或为空）时，把 1.0 的旧库搬过来一次。
// 迁移后把旧文件改名，之后启动不会再扫描或复制。
void migrateLegacyDatabaseOnce(const QString &targetPath)
{
    if (QFileInfo(targetPath).size() > 0) {
        return;
    }

    const QString legacyPath = legacyDatabasePath();
    if (!QFile::exists(legacyPath) || QFileInfo(legacyPath).size() == 0) {
        return;
    }

    QDir().mkpath(QFileInfo(targetPath).absolutePath());
    QFile::remove(targetPath); // 可能残留一个 0 字节的空库
    if (!QFile::copy(legacyPath, targetPath)) {
        qWarning() << "Failed to migrate legacy database from" << legacyPath << "to" << targetPath;
        return;
    }

    qInfo() << "Migrated legacy database from" << legacyPath << "to" << targetPath;
    QFile::remove(legacyPath + QStringLiteral(".migrated"));
    if (!QFile::rename(legacyPath, legacyPath + QStringLiteral(".migrated"))) {
        qWarning() << "Migrated database but could not rename legacy file:" << legacyPath;
    }
}

bool ensureUsageRecordsTable(QSqlDatabase &db)
{
    if (!db.isOpen()) {
        return false;
    }

    QSqlQuery query(db);
    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS usage_records ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "date TEXT NOT NULL,"
            "app_name TEXT NOT NULL,"
            "window_title TEXT,"
            "app_path TEXT,"
            "duration_seconds INTEGER NOT NULL,"
            "tracked_at TEXT"
            ")")) {
        qWarning() << "Failed to create usage_records table:" << query.lastError().text();
        return false;
    }

    // 1.0 的旧表没有 app_path / tracked_at，仅在缺列时补一次。
    QSet<QString> columns;
    if (query.exec(QStringLiteral("PRAGMA table_info(usage_records)"))) {//sqlite的PRAGMA table_info命令可以获取表的列信息
        while (query.next()) {
            columns.insert(query.value(1).toString());//获取字段名
        }
    }
    if (!columns.contains(QStringLiteral("app_path"))) {
        query.exec(QStringLiteral("ALTER TABLE usage_records ADD COLUMN app_path TEXT"));
    }
    if (!columns.contains(QStringLiteral("tracked_at"))) {
        query.exec(QStringLiteral("ALTER TABLE usage_records ADD COLUMN tracked_at TEXT"));
    }
    return true;
}

bool ensureAIReportsTable(QSqlDatabase &db)
{
    if (!db.isOpen()) {
        return false;
    }

    QSqlQuery query(db);
    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS ai_reports ("
            "report_id TEXT PRIMARY KEY,"
            "start_date TEXT,"
            "end_date TEXT,"
            "report_type TEXT,"
            "content TEXT,"
            "created_at TEXT,"
            "serial_number INTEGER,"
            "is_auto_generated INTEGER"
            ")")) {
        qWarning() << "Failed to create ai_reports table:" << query.lastError().text();
        return false;
    }
    return true;
}

QList<UsageRecord> readRecords(QSqlQuery &query)
{
    QList<UsageRecord> records;
    while (query.next()) {
        UsageRecord record;
        record.id = query.value(0).toInt();
        record.date = query.value(1).toString();
        record.appName = query.value(2).toString();
        record.windowTitle = query.value(3).toString();
        record.appPath = query.value(4).toString();
        record.durationSeconds = query.value(5).toInt();
        record.trackedAt = query.value(6).toString();
        records.append(record);
    }
    return records;
}
//COALESCE() 是 SQL 的空值处理,它返回第一个非空值，如果所有值都为空，则返回 NULL
const char *kSelectRecords =
    "SELECT id, date, app_name, window_title, COALESCE(app_path, ''), duration_seconds, "
    "COALESCE(tracked_at, date || ' 00:00:00') "
    "FROM usage_records ";

} // namespace

Database::Database()
{
}

Database::~Database()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool Database::init()
{
    if (m_db.isOpen()) {
        return true;
    }

    const QString path = databasePath();
    QDir().mkpath(dataDirectory());
    migrateLegacyDatabaseOnce(path);//尝试迁移旧库，如果没有新版本库的话

    if (QSqlDatabase::contains(QString::fromLatin1(kConnectionName))) {//移除同名连接
        QSqlDatabase::removeDatabase(QString::fromLatin1(kConnectionName));
    }

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QString::fromLatin1(kConnectionName));
    m_db.setDatabaseName(path);

    if (!m_db.open()) {
        qWarning() << "Failed to open database:" << path << m_db.lastError().text();
        return false;
    }

    qInfo() << "Using database:" << path;
    return ensureTable();
}

bool Database::ensureTable()
{
    return ensureUsageRecordsTable(m_db) && ensureAIReportsTable(m_db);
}

bool Database::addRecord(const QString &date,
                         const QString &appName,
                         const QString &windowTitle,
                         const QString &appPath,
                         int durationSeconds,
                         const QString &trackedAt)
{
    if (!m_db.isOpen() && !init()) {
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("INSERT INTO usage_records (date, app_name, window_title, app_path, duration_seconds, tracked_at) "
                  "VALUES (:date, :app_name, :window_title, :app_path, :duration_seconds, :tracked_at)");
    query.bindValue(":date", date);
    query.bindValue(":app_name", appName);
    query.bindValue(":window_title", windowTitle);
    query.bindValue(":app_path", appPath);
    query.bindValue(":duration_seconds", durationSeconds);
    query.bindValue(":tracked_at", trackedAt);
    return query.exec();
}

QList<UsageRecord> Database::queryToday() const
{
    if (!m_db.isOpen()) {
        return {};
    }

    QSqlQuery query(m_db);
    query.prepare(QString::fromLatin1(kSelectRecords) + QStringLiteral("WHERE date = :date"));
    query.bindValue(":date", QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd")));
    if (!query.exec()) {
        return {};
    }
    return readRecords(query);
}

QList<UsageRecord> Database::queryWeekly() const
{
    const QString startDate = QDate::currentDate().addDays(-6).toString(QStringLiteral("yyyy-MM-dd"));
    return querySinceDate(startDate);
}

QList<UsageRecord> Database::queryPreviousWeek() const
{
    if (!m_db.isOpen()) {
        return {};
    }

    const QDate today = QDate::currentDate();
    QSqlQuery query(m_db);
    query.prepare(QString::fromLatin1(kSelectRecords)
                  + QStringLiteral("WHERE date >= :start_date AND date <= :end_date"));
    query.bindValue(":start_date", today.addDays(-13).toString(QStringLiteral("yyyy-MM-dd")));
    query.bindValue(":end_date", today.addDays(-7).toString(QStringLiteral("yyyy-MM-dd")));
    if (!query.exec()) {
        return {};
    }
    return readRecords(query);
}

QList<UsageRecord> Database::querySinceDate(const QString &startDate) const
{
    if (!m_db.isOpen()) {
        return {};
    }

    QSqlQuery query(m_db);
    query.prepare(QString::fromLatin1(kSelectRecords) + QStringLiteral("WHERE date >= :start_date"));
    query.bindValue(":start_date", startDate);
    if (!query.exec()) {
        return {};
    }
    return readRecords(query);
}

bool Database::saveAIReport(const AIReport &report)
{
    if (!m_db.isOpen() && !init()) {
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("INSERT OR REPLACE INTO ai_reports "
                  "(report_id, start_date, end_date, report_type, content, "
                  "created_at, serial_number, is_auto_generated) "
                  "VALUES (:report_id, :start_date, :end_date, :report_type, :content, "
                  ":created_at, :serial_number, :is_auto_generated)");
    query.bindValue(":report_id", report.reportId);
    query.bindValue(":start_date", report.startDate);
    query.bindValue(":end_date", report.endDate);
    query.bindValue(":report_type", report.reportType);
    query.bindValue(":content", report.content);
    query.bindValue(":created_at", report.createdAt);
    query.bindValue(":serial_number", report.serialNumber);
    query.bindValue(":is_auto_generated", report.isAutoGenerated ? 1 : 0);
    if (!query.exec()) {
        qWarning() << "Failed to save AI report:" << query.lastError().text();
        return false;
    }
    return true;
}

QList<AIReport> Database::queryAIReports() const
{
    QList<AIReport> reports;
    if (!m_db.isOpen()) {
        return reports;
    }

    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral(
            "SELECT report_id, start_date, end_date, report_type, content, "
            "created_at, serial_number, is_auto_generated "
            "FROM ai_reports ORDER BY created_at DESC, serial_number DESC"))) {
        qWarning() << "Failed to query AI reports:" << query.lastError().text();
        return reports;
    }

    while (query.next()) {
        AIReport report;
        report.reportId = query.value(0).toString();
        report.startDate = query.value(1).toString();
        report.endDate = query.value(2).toString();
        report.reportType = query.value(3).toString();
        report.content = query.value(4).toString();
        report.createdAt = query.value(5).toString();
        report.serialNumber = query.value(6).toInt();
        report.isAutoGenerated = query.value(7).toInt() != 0;
        reports.append(report);
    }
    return reports;
}

bool Database::removeAIReport(const QString &reportId)
{
    if (!m_db.isOpen()) {
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("DELETE FROM ai_reports WHERE report_id = :report_id"));
    query.bindValue(":report_id", reportId);
    if (!query.exec()) {
        qWarning() << "Failed to remove AI report:" << query.lastError().text();
        return false;
    }
    return true;
}
