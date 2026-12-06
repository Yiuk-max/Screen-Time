#pragma once

#include <QObject>
#include <QString>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QList>
#include "database.h"

enum class AIReportKind {
    Daily,
    Weekly
};

class AIReporter : public QObject
{
    Q_OBJECT

public:
    explicit AIReporter(QObject *parent = nullptr);

    // 自定义提示词文件：%LOCALAPPDATA%/ScreenTime/prompt.txt
    // 文件不存在或为空时，用代码里的默认提示词重新创建。
    static QString promptFilePath();
    static bool ensurePromptFile();

    void setApiKey(const QString &apiKey);
    void setApiEndpoint(const QString &endpoint);
    void setModel(const QString &model);
    // 切换服务商：deepseek / openai，同时设置对应的接口地址、默认模型与输出上限。
    void setProvider(const QString &providerId);
    // 某个服务商保存 API Key 用的 QSettings 键。
    static QString apiKeySettingsKey(const QString &providerId);
    // 设置 AI 报告的输出语言 空或中文时输出中文
    void setOutputLanguage(const QString &languageName);

    void generateReport(AIReportKind kind,
                        const QList<UsageRecord> &records,
                        const QList<UsageRecord> &compareRecords = {});

    void generateWeeklyReport(const QList<UsageRecord> &thisWeekRecords,
                              const QList<UsageRecord> &previousWeekRecords = {});

signals:
    void reportGenerated(const QString &report);
    void reportFailed(const QString &error);
    void requestProgress(qint64 bytesReceived, qint64 bytesTotal);

private slots:
    void onReplyFinished();

private:
    QString buildPrompt(AIReportKind kind,
                        const QList<UsageRecord> &records,
                        const QList<UsageRecord> &compareRecords) const;
    QString buildStatisticsBlock(AIReportKind kind,
                                 const QList<UsageRecord> &records,
                                 const QList<UsageRecord> &compareRecords) const;
    QString formatWeekComparison(int thisSeconds, int previousSeconds) const;
    int totalDurationSeconds(const QList<UsageRecord> &records) const;
    QString systemPromptForKind(AIReportKind kind) const;
    QString outputLanguageDirective() const;
    bool isChineseOutput() const;
    QString promptFileContent() const;

    QNetworkAccessManager m_networkManager;
    QString m_apiKey;
    QString m_apiEndpoint;
    QString m_model;
    int m_maxTokens = 131072;
    QString m_outputLanguage = QStringLiteral("简体中文");
    QNetworkReply *m_currentReply = nullptr;
};
