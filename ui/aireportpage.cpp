#include "aireportpage.h"
#include "core/aireporter.h"
#include "core/database.h"
#include "i18n/translationmanager.h"
#include "theme/thememanager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QSettings>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QDate>
#include <QDateTime>
#include <QEvent>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QStyle>
#include <QUuid>
#include <algorithm>
#include <QRegularExpression>

namespace {

// 主题化勾选框：圆角方框 + 强调色勾号，和 app 其它控件风格一致。
class ThemedCheckBox : public QCheckBox
{
public:
    explicit ThemedCheckBox(QWidget *parent = nullptr)
        : QCheckBox(parent)
    {
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover, true);
        connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this,
                [this](const Theme &) { updateGeometry(); update(); });
    }

    QSize sizeHint() const override
    {
        const QFontMetrics fm(font());
        const int box = 16;
        const int gap = 8;
        return QSize(box + gap + fm.horizontalAdvance(text()),
                     qMax(box + 4, fm.height()));
    }
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const ColorTokens &c = ThemeManager::instance().theme().colors;
        const int box = 16;
        const QRectF boxRect(0.7, (height() - box) / 2.0 + 0.7, box - 1.4, box - 1.4);

        const bool on = isChecked();
        QColor borderColor = on ? c.accent : c.inputBorder;
        if (underMouse() && !on) {
            borderColor = c.focus;
        }
        p.setPen(QPen(borderColor, 1.4));
        p.setBrush(on ? c.accent : c.inputBackground);
        p.drawRoundedRect(boxRect, 4, 4);

        if (on) {
            QPainterPath check;
            check.moveTo(boxRect.left() + 3.4, boxRect.center().y());
            check.lineTo(boxRect.left() + 6.4, boxRect.bottom() - 3.8);
            check.lineTo(boxRect.right() - 3.0, boxRect.top() + 4.2);
            p.setPen(QPen(c.accentText, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            p.drawPath(check);
        }

        p.setPen(isEnabled() ? c.textPrimary : c.textDisabled);
        p.drawText(QRect(box + 8, 0, width() - box - 8, height()),
                   Qt::AlignLeft | Qt::AlignVCenter, text());
    }

    void enterEvent(QEnterEvent *event) override
    {
        QCheckBox::enterEvent(event);
        update();
    }
    void leaveEvent(QEvent *event) override
    {
        QCheckBox::leaveEvent(event);
        update();
    }
};

// 固定尺寸的展开/收起箭头，避免两个状态的字形宽度不同导致标题左右跳动。
class ChevronIndicator : public QWidget
{
public:
    explicit ChevronIndicator(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setFixedSize(24, 24);
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this,
                [this](const Theme &) { update(); });
    }

    void setExpanded(bool expanded)
    {
        if (m_expanded == expanded) {
            return;
        }
        m_expanded = expanded;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const ColorTokens &c = ThemeManager::instance().theme().colors;
        p.setPen(QPen(c.textSecondary, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);

        const QPointF center = rect().center();
        QPainterPath path;
        if (m_expanded) {
            path.moveTo(center.x() - 6.0, center.y() - 3.0);
            path.lineTo(center.x(), center.y() + 3.0);
            path.lineTo(center.x() + 6.0, center.y() - 3.0);
        } else {
            path.moveTo(center.x() - 3.0, center.y() - 6.0);
            path.lineTo(center.x() + 3.0, center.y());
            path.lineTo(center.x() - 3.0, center.y() + 6.0);
        }
        p.drawPath(path);
    }

private:
    bool m_expanded = false;
};

// 单条报告卡片：头部显示类型/时间，点击头部向下展开正文。
class ReportCard : public QFrame
{
public:
    ReportCard(const AIReport &report, const QString &title,
               const QString &createdText, QWidget *parent)
        : QFrame(parent)
    {
        setObjectName(QStringLiteral("aiReportBlock"));
        setProperty("reportId", report.reportId);

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(16, 12, 16, 12);
        layout->setSpacing(8);

        m_header = new QFrame(this);
        m_header->setObjectName(QStringLiteral("aiReportHeader"));
        m_header->setCursor(Qt::PointingHandCursor);

        auto *headerLayout = new QHBoxLayout(m_header);
        headerLayout->setContentsMargins(0, 0, 0, 0);
        headerLayout->setSpacing(10);

        m_arrow = new ChevronIndicator(m_header);

        auto *textLayout = new QVBoxLayout();
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(2);

        auto *titleLabel = new QLabel(title, m_header);
        titleLabel->setObjectName(QStringLiteral("aiReportBlockTitle"));
        titleLabel->setWordWrap(true);
        titleLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);

        auto *createdLabel = new QLabel(createdText, m_header);
        createdLabel->setObjectName(QStringLiteral("aiReportTime"));
        createdLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);

        textLayout->addWidget(titleLabel);
        textLayout->addWidget(createdLabel);

        m_deleteButton = new QPushButton(QStringLiteral("×"), m_header);
        m_deleteButton->setObjectName(QStringLiteral("deleteReportButton"));
        m_deleteButton->setCursor(Qt::PointingHandCursor);
        i18nSetToolTip(m_deleteButton, "report.delete_tooltip");

        headerLayout->addWidget(m_arrow, 0, Qt::AlignTop);
        headerLayout->addLayout(textLayout, 1);
        headerLayout->addWidget(m_deleteButton, 0, Qt::AlignTop);

        layout->addWidget(m_header);

        m_divider = new QFrame(this);
        m_divider->setObjectName(QStringLiteral("aiReportDivider"));
        m_divider->setFixedHeight(1);
        m_divider->hide();
        layout->addWidget(m_divider);

        m_content = new QLabel(report.content, this);
        m_content->setObjectName(QStringLiteral("aiReportBlockContent"));
        m_content->setWordWrap(true);
        m_content->hide();
        layout->addWidget(m_content);

        if (report.isAutoGenerated) {
            m_autoTag = new QLabel(this);
            m_autoTag->setObjectName(QStringLiteral("aiReportAutoTag"));
            i18nSetText(m_autoTag, "report.auto_generated");
            m_autoTag->hide();
            layout->addWidget(m_autoTag);
        }

        m_header->installEventFilter(this);
    }

    QPushButton *deleteButton() const { return m_deleteButton; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == m_header && event->type() == QEvent::MouseButtonRelease) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                setExpanded(!m_expanded);
                return true;
            }
        }
        return QFrame::eventFilter(watched, event);
    }

private:
    void setExpanded(bool expanded)
    {
        m_expanded = expanded;
        m_divider->setVisible(expanded);
        m_content->setVisible(expanded);
        if (m_autoTag) {
            m_autoTag->setVisible(expanded);
        }
        m_arrow->setExpanded(expanded);
    }

    QFrame *m_header = nullptr;
    ChevronIndicator *m_arrow = nullptr;
    QFrame *m_divider = nullptr;
    QLabel *m_content = nullptr;
    QLabel *m_autoTag = nullptr;
    QPushButton *m_deleteButton = nullptr;
    bool m_expanded = false;
};

} // namespace

AIReportPage::AIReportPage(Database *database, QWidget *parent)
    : QWidget(parent)
    , m_database(database)
{
    m_reporter = new AIReporter(this);
    applyOutputLanguage();

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(12);

    auto *title = new QLabel(this);
    title->setObjectName(QStringLiteral("pageTitle"));
    i18nSetText(title, "report.title");
    mainLayout->addWidget(title);

    auto *buttonRow = new QFrame(this);
    buttonRow->setObjectName(QStringLiteral("aiReportButtonRow"));
    auto *buttonLayout = new QHBoxLayout(buttonRow);
    buttonLayout->setContentsMargins(14, 12, 14, 12);
    buttonLayout->setSpacing(12);

    m_generateTodayButton = new QPushButton(buttonRow);
    m_generateWeekButton = new QPushButton(buttonRow);
    m_exportButton = new QPushButton(buttonRow);
    i18nSetText(m_generateTodayButton, "report.generate_today");
    i18nSetText(m_generateWeekButton, "report.generate_week");
    i18nSetText(m_exportButton, "report.export");
    m_generateTodayButton->setObjectName(QStringLiteral("primaryButton"));
    m_generateWeekButton->setObjectName(QStringLiteral("primaryButton"));
    m_exportButton->setObjectName(QStringLiteral("primaryButton"));
    m_statusLabel = new QLabel(buttonRow);
    m_statusLabel->setObjectName(QStringLiteral("aiReportStatus"));
    // 状态文字过长时允许收缩，避免把右侧的筛选挤出可视区域。
    m_statusLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    m_generateTodayButton->setCursor(Qt::PointingHandCursor);
    m_generateWeekButton->setCursor(Qt::PointingHandCursor);
    m_exportButton->setCursor(Qt::PointingHandCursor);
    m_exportButton->setEnabled(false);

    connect(m_generateTodayButton, &QPushButton::clicked, this, &AIReportPage::onGenerateTodayClicked);
    connect(m_generateWeekButton, &QPushButton::clicked, this, &AIReportPage::onGenerateWeekClicked);
    connect(m_exportButton, &QPushButton::clicked, this, &AIReportPage::onExportClicked);

    buttonLayout->addWidget(m_generateTodayButton);
    buttonLayout->addWidget(m_generateWeekButton);
    buttonLayout->addWidget(m_exportButton);
    buttonLayout->addWidget(m_statusLabel);
    buttonLayout->addStretch();

    // 筛选放在同一栏最右侧
    auto *filterLabel = new QLabel(buttonRow);
    i18nSetText(filterLabel, "report.filter_label");
    m_dailyFilter = new ThemedCheckBox(buttonRow);
    i18nSetText(m_dailyFilter, "report.filter_daily");
    m_weeklyFilter = new ThemedCheckBox(buttonRow);
    i18nSetText(m_weeklyFilter, "report.filter_weekly");
    m_dailyFilter->setChecked(true);
    m_weeklyFilter->setChecked(true);

    connect(m_dailyFilter, &QCheckBox::toggled, this,
            [this](bool) { rebuildReportBlocks(); });
    connect(m_weeklyFilter, &QCheckBox::toggled, this,
            [this](bool) { rebuildReportBlocks(); });

    buttonLayout->addWidget(filterLabel);
    buttonLayout->addWidget(m_dailyFilter);
    buttonLayout->addWidget(m_weeklyFilter);

    mainLayout->addWidget(buttonRow);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->viewport()->setAutoFillBackground(false);

    // 固定显示滚动条（不需要滚动时隐藏滑块），保证收起/展开报告时卡片宽度不变。
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    QScrollBar *verticalScrollBar = m_scrollArea->verticalScrollBar();
    verticalScrollBar->setProperty("scrollable", false);
    connect(verticalScrollBar, &QScrollBar::rangeChanged, this,
            [verticalScrollBar](int min, int max) {
                const bool scrollable = max > min;
                if (verticalScrollBar->property("scrollable").toBool() == scrollable) {
                    return;
                }
                verticalScrollBar->setProperty("scrollable", scrollable);
                verticalScrollBar->style()->unpolish(verticalScrollBar);
                verticalScrollBar->style()->polish(verticalScrollBar);
                verticalScrollBar->update();
            });

    m_reportsContainer = new QWidget(m_scrollArea);
    m_reportsContainer->setAutoFillBackground(false);
    m_reportsLayout = new QVBoxLayout(m_reportsContainer);
    m_reportsLayout->setContentsMargins(0, 0, 10, 0);
    m_reportsLayout->setSpacing(12);
    m_reportsLayout->addStretch();

    m_scrollArea->setWidget(m_reportsContainer);
    mainLayout->addWidget(m_scrollArea, 1);

    connect(m_reporter, &AIReporter::reportGenerated, this, &AIReportPage::onReportGenerated);
    connect(m_reporter, &AIReporter::reportFailed, this, &AIReportPage::onReportFailed);
    connect(m_reporter, &AIReporter::requestProgress, this, &AIReportPage::onRequestProgress);

    loadReports();
}

void AIReportPage::setAIEnabled(bool enabled)
{
    m_aiEnabled = enabled;
    m_generateTodayButton->setEnabled(enabled);
    m_generateWeekButton->setEnabled(enabled);

    if (!enabled) {
        m_statusLabel->setText(i18n("report.disabled_hint"));
    } else {
        m_statusLabel->setText(QString());
    }
}

void AIReportPage::setApiKey(const QString &apiKey)
{
    if (m_reporter) {
        m_reporter->setApiKey(apiKey);
    }
}

void AIReportPage::retranslateUi()
{
    i18nRetranslate(this);
    applyOutputLanguage();
    m_statusLabel->setText(m_aiEnabled ? QString() : i18n("report.disabled_hint"));
    // 报告标题是带日期的格式化文本，随语言重建。
    rebuildReportBlocks();
}

void AIReportPage::applyOutputLanguage()
{
    const QString id = TranslationManager::instance().languageId();
    for (const LanguageInfo &info : TranslationManager::instance().languages()) {
        if (info.id == id) {
            m_reporter->setOutputLanguage(info.englishName);
            return;
        }
    }
    m_reporter->setOutputLanguage(QStringLiteral("简体中文"));
}

void AIReportPage::onGenerateTodayClicked()
{
    triggerGenerate(ReportKind::Daily, false);
}

void AIReportPage::onGenerateWeekClicked()
{
    triggerGenerate(ReportKind::Weekly, false);
}

bool AIReportPage::triggerGenerate(ReportKind kind, bool autoGenerated)
{
    if (!m_aiEnabled || !m_database) {
        if (!autoGenerated) {
            QMessageBox::warning(this, i18n("report.tip"), i18n("report.need_enable"));
        }
        return false;
    }

    QSettings settings(QStringLiteral("ScreenTime"), QStringLiteral("ScreenTime"));
    const QString provider = settings.value(QStringLiteral("ai/provider"), QStringLiteral("deepseek")).toString();
    const QString apiKey = settings.value(AIReporter::apiKeySettingsKey(provider)).toString();
    if (apiKey.isEmpty()) {
        if (!autoGenerated) {
            QMessageBox::warning(this, i18n("report.tip"), i18n("report.need_api_key"));
        }
        return false;
    }

    if (!ensureAIDataTransferConsent(autoGenerated)) {
        return false;
    }

    m_reporter->setProvider(provider);
    m_reporter->setApiKey(apiKey);
    m_pendingReportKind = kind;
    m_pendingAutoGenerated = autoGenerated;

    if (kind == ReportKind::Daily) {
        m_generateTodayButton->setEnabled(false);
        m_statusLabel->setText(i18n("report.generating_today"));
        m_reporter->generateReport(AIReportKind::Daily, m_database->queryToday(), {});
    } else {
        m_generateWeekButton->setEnabled(false);
        m_statusLabel->setText(i18n("report.generating_week"));
        m_reporter->generateReport(AIReportKind::Weekly,
                                   m_database->queryWeekly(),
                                   m_database->queryPreviousWeek());
    }

    return true;
}

bool AIReportPage::ensureAIDataTransferConsent(bool autoGenerated)
{
    QSettings settings(QStringLiteral("ScreenTime"), QStringLiteral("ScreenTime"));
    if (settings.value(QStringLiteral("ai/data_transfer_consent"), false).toBool()) {
        return true;
    }

    QMessageBox box(this);
    box.setIcon(QMessageBox::Information);
    box.setWindowTitle(i18n("report.consent_title"));
    box.setText(i18n("report.consent_body"));
    QPushButton *agreeButton = box.addButton(i18n("report.agree"), QMessageBox::AcceptRole);
    box.addButton(i18n("report.cancel"), QMessageBox::RejectRole);
    box.setDefaultButton(agreeButton);
    box.exec();

    if (box.clickedButton() != agreeButton) {
        if (!autoGenerated) {
            m_statusLabel->setText(i18n("report.cancelled"));
        }
        return false;
    }

    settings.setValue(QStringLiteral("ai/data_transfer_consent"), true);
    settings.sync();
    return true;
}

void AIReportPage::onReportGenerated(const QString &report)
{
    m_generateTodayButton->setEnabled(m_aiEnabled);
    m_generateWeekButton->setEnabled(m_aiEnabled);
    m_statusLabel->setText(i18n("report.done"));

    const AIReport newReport = buildReportFromResponse(report, m_pendingReportKind, m_pendingAutoGenerated);
    m_pendingAutoGenerated = false;

    saveReport(newReport);
    rebuildReportBlocks();
    m_exportButton->setEnabled(true);
}

void AIReportPage::onReportFailed(const QString &error)
{
    m_generateTodayButton->setEnabled(m_aiEnabled);
    m_generateWeekButton->setEnabled(m_aiEnabled);
    m_pendingAutoGenerated = false;
    m_statusLabel->setText(i18n("report.failed").arg(error));
}

void AIReportPage::onRequestProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    if (bytesTotal > 0) {
        const int percent = bytesReceived * 100 / bytesTotal;
        m_statusLabel->setText(i18n("report.receiving").arg(percent));
    }
}

void AIReportPage::onExportClicked()
{
    const QString fileName = QFileDialog::getSaveFileName(
        this,
        i18n("report.export_dialog"),
        i18n("report.export_default_name").arg(QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"))),
        i18n("report.export_filter"));

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, i18n("report.error"), i18n("report.cannot_create"));
        return;
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);

    for (const AIReport &report : m_reports) {
        stream << QStringLiteral("## %1\n\n").arg(reportTitleText(report));
        stream << report.content << QStringLiteral("\n\n---\n\n");
    }

    file.close();
    QMessageBox::information(this, i18n("report.success"), i18n("report.exported"));
}

void AIReportPage::loadReports()
{
    if (!m_database) {
        return;
    }

    m_reports = m_database->queryAIReports();
    if (m_reports.isEmpty()) {
        return;
    }

    rebuildReportBlocks();
    m_exportButton->setEnabled(true);
}

void AIReportPage::saveReport(const AIReport &report)
{
    if (m_database) {
        m_database->saveAIReport(report);
    }
    m_reports.prepend(report);
}

int AIReportPage::nextSerialNumberForDate(const QDate &date) const
{
    const QString dateText = date.toString(QStringLiteral("yyyy-MM-dd"));
    int maxSerial = 0;
    for (const AIReport &report : m_reports) {
        if (report.endDate == dateText || report.createdAt.startsWith(dateText)) {
            maxSerial = qMax(maxSerial, report.serialNumber);
        }
    }
    return maxSerial + 1;
}

AIReport AIReportPage::buildReportFromResponse(const QString &report,
                                                   ReportKind kind,
                                                   bool autoGenerated) const
{
    const QDate today = QDate::currentDate();
    const QString todayText = today.toString(QStringLiteral("yyyy-MM-dd"));

    AIReport newReport;
    newReport.reportId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    newReport.createdAt = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    newReport.serialNumber = nextSerialNumberForDate(today);
    newReport.isAutoGenerated = autoGenerated;
    newReport.content = formatReportContent(report, kind == ReportKind::Daily ? QStringLiteral("daily")
                                                                            : QStringLiteral("weekly"));

    if (kind == ReportKind::Daily) {
        newReport.reportType = QStringLiteral("daily");
        newReport.startDate = todayText;
        newReport.endDate = todayText;
    } else {
        newReport.reportType = QStringLiteral("weekly");
        newReport.startDate = today.addDays(-6).toString(QStringLiteral("yyyy-MM-dd"));
        newReport.endDate = todayText;
    }

    return newReport;
}

QString AIReportPage::reportTitleText(const AIReport &report) const
{
    QString title;
    if (report.reportType == QStringLiteral("daily")) {
        title = i18n("report.card_daily").arg(report.endDate);
    } else {
        title = i18n("report.card_weekly").arg(report.startDate, report.endDate);
    }
    if (report.serialNumber > 0) {
        title += QStringLiteral("  #%1").arg(report.serialNumber);
    }
    return title;
}

QWidget *AIReportPage::createReportCard(const AIReport &report)
{
    auto *card = new ReportCard(
        report,
        reportTitleText(report),
        i18n("report.card_created").arg(report.createdAt),
        m_reportsContainer);

    connect(card->deleteButton(), &QPushButton::clicked, this,
            [this, reportId = report.reportId]() {
                const auto answer = QMessageBox::question(
                    this,
                    i18n("report.delete_title"),
                    i18n("report.delete_body"),
                    QMessageBox::Yes | QMessageBox::No,
                    QMessageBox::No);
                if (answer == QMessageBox::Yes) {
                    removeReport(reportId);
                }
            });

    return card;
}

void AIReportPage::rebuildReportBlocks()
{
    while (m_reportsLayout->count() > 1) {
        QLayoutItem *item = m_reportsLayout->takeAt(0);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    const bool showDaily = !m_dailyFilter || m_dailyFilter->isChecked();
    const bool showWeekly = !m_weeklyFilter || m_weeklyFilter->isChecked();

    int cardCount = 0;
    for (const AIReport &report : m_reports) {
        const bool isDaily = report.reportType == QStringLiteral("daily");
        if ((isDaily && !showDaily) || (!isDaily && !showWeekly)) {
            continue;
        }
        m_reportsLayout->insertWidget(m_reportsLayout->count() - 1,
                                      createReportCard(report));
        ++cardCount;
    }

    if (cardCount == 0) {
        auto *hint = new QLabel(m_reportsContainer);
        hint->setObjectName(QStringLiteral("aiReportEmptyHint"));
        hint->setAlignment(Qt::AlignCenter);
        i18nSetText(hint, (!showDaily && !showWeekly) ? "report.empty_select"
                                                      : "report.empty");
        m_reportsLayout->insertWidget(m_reportsLayout->count() - 1, hint);
    }
}

void AIReportPage::removeReport(const QString &reportId)
{
    m_reports.erase(
        std::remove_if(m_reports.begin(), m_reports.end(),
                       [&reportId](const AIReport &report) { return report.reportId == reportId; }),
        m_reports.end());

    if (m_database) {
        m_database->removeAIReport(reportId);
    }

    rebuildReportBlocks();

    if (m_reports.isEmpty()) {
        m_exportButton->setEnabled(false);
    }
}

QString AIReportPage::formatReportContent(const QString &aiResponse, const QString &reportType) const
{
    Q_UNUSED(reportType);
    QString out = aiResponse;
    out.replace(QRegularExpression(QStringLiteral("^#{1,6}\\s*"), QRegularExpression::MultilineOption), QString());
    out.replace(QStringLiteral("**"), QString());
    out.replace(QStringLiteral("__"), QString());
    out.replace(QStringLiteral("```"), QString());
    out.replace(QRegularExpression(QStringLiteral("^---\\s*$"), QRegularExpression::MultilineOption), QString());
    return out.trimmed();
}
