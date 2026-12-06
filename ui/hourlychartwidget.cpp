#include "hourlychartwidget.h"

#include "i18n/translationmanager.h"
#include "theme/thememanager.h"

#include <QEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>

static QString formatDurationFromMinutes(int minutes)
{
    const int hours = minutes / 60;
    const int mins = minutes % 60;
    return i18n("duration.hm").arg(hours).arg(mins);
}

HourlyChartWidget::HourlyChartWidget(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(0);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_sessionSeed = QRandomGenerator::global()->generate();
    rebuildRenderer();
    // 颜色全部来自当前 Theme，主题切换时自动重绘。
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this,
            [this](const Theme &) {
                rebuildRenderer();
                update();
            });
}

void HourlyChartWidget::rebuildRenderer()
{
    const Theme &theme = ThemeManager::instance().theme();
    if (theme.barAssetSet == QStringLiteral("christmas")) {
        m_barRenderer = std::make_unique<ChristmasBarRenderer>(m_sessionSeed);
    } else {
        m_barRenderer = std::make_unique<SolidBarRenderer>();
    }
}

void HourlyChartWidget::setDailyData(const QVector<int> &minutesByHour,
                                     const QMap<int, QVector<QPair<QString, int>>> &topAppsByHour)
{
    setChartData(minutesByHour, {}, topAppsByHour, {}, true);
}

void HourlyChartWidget::setChartData(const QVector<int> &minutesByBucket,
                                     const QStringList &bucketLabels,
                                     const QMap<int, QVector<QPair<QString, int>>> &topAppsByBucket,
                                     const QMap<QString, QIcon> &appIconsByName,
                                     bool hourRangeTooltip,
                                     int fixedMaxMinutes,
                                     int tickIntervalMinutes,
                                     int hoursPerBucket,
                                     const QVector<int> &barMinutesByBucket)
{
    m_minutesByBucket = minutesByBucket;
    m_barMinutesByBucket = barMinutesByBucket.isEmpty() ? minutesByBucket
                                                        : barMinutesByBucket;
    m_bucketLabels = bucketLabels;
    m_topAppsByBucket = topAppsByBucket;
    m_appIconsByName = appIconsByName;
    m_hourRangeTooltip = hourRangeTooltip;
    m_fixedMaxMinutes = fixedMaxMinutes;
    m_tickIntervalMinutes = qMax(1, tickIntervalMinutes);
    m_hoursPerBucket = qMax(1, hoursPerBucket);
    update();
}

void HourlyChartWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const ChartTokens &chartTheme = ThemeManager::instance().theme().colors.chart;
    p.fillRect(rect(), chartTheme.background);

    const QRect area = chartRect();
    if (area.width() <= 0 || area.height() <= 0) {
        return;
    }

    const QColor gridColor = chartTheme.grid;
    const QColor axisTextColor = chartTheme.axisText;
    int maxMinutes = (m_fixedMaxMinutes > 0) ? m_fixedMaxMinutes : 30;
    if (m_fixedMaxMinutes <= 0) {
        for (int value : m_minutesByBucket) {
            maxMinutes = qMax(maxMinutes, value);
        }
        maxMinutes = ((maxMinutes + 29) / 30) * 30;
    }

    QPen gridPen(gridColor);
    gridPen.setStyle(Qt::DashLine);
    gridPen.setWidth(1);
    p.setPen(gridPen);

    QVector<int> yTicks;
    for (int tick = 0; tick <= maxMinutes; tick += m_tickIntervalMinutes) {
        yTicks.append(tick);
    }
    if (yTicks.isEmpty() || yTicks.last() != maxMinutes) {
        yTicks.append(maxMinutes);
    }
    for (int minute : yTicks) {
        const double t = static_cast<double>(minute) / maxMinutes;
        const int y = area.bottom() - static_cast<int>(t * area.height());
        p.drawLine(area.left(), y, area.right(), y);

        p.setPen(axisTextColor);
        p.drawText(area.right() + 8, y + 5, i18n("chart.minutes").arg(minute));
        p.setPen(gridPen);
    }

    p.setPen(axisTextColor);
    const int bucketCount = m_minutesByBucket.isEmpty() ? 1 : m_minutesByBucket.size();
    const double slotWidth = static_cast<double>(area.width()) / bucketCount;
    for (int i = 0; i < bucketCount; ++i) {
        if (bucketCount > 12 && i % 3 != 0) {
            continue;
        }
        const int x = area.left() + static_cast<int>((i + 0.5) * slotWidth);
        QString label = (i < m_bucketLabels.size()) ? m_bucketLabels[i] : QString::number(i);
        p.drawText(x - 18, area.bottom() + 28, label);
    }

    // 主体柱子之前先画间隙补充素材（雪人、路灯、小树等）。
    // 只在左右两侧都有柱子的空隙里插入。
    if (m_barRenderer) {
        const int gapCount = bucketCount - 1;
        for (int gap = 0; gap < gapCount; ++gap) {
            const bool leftHasBar =
                gap < m_barMinutesByBucket.size() && m_barMinutesByBucket[gap] > 0;
            const bool rightHasBar =
                gap + 1 < m_barMinutesByBucket.size() &&
                m_barMinutesByBucket[gap + 1] > 0;
            if (leftHasBar && rightHasBar) {
                m_barRenderer->paintGap(p, area, gap, gapCount);
            }
        }
    }

    for (int i = 0; i < bucketCount; ++i) {
        const int minutes = (i < m_minutesByBucket.size()) ? m_minutesByBucket[i] : 0;
        const int barMinutes =
            (i < m_barMinutesByBucket.size()) ? m_barMinutesByBucket[i] : minutes;
        if (barMinutes <= 0) {
            continue;
        }
        if (m_barRenderer) {
            m_barRenderer->paintBar(p, area, i, bucketCount, minutes, barMinutes, maxMinutes);
        }
    }

    if (m_hoverBucket >= 0 && m_hoverBucket < bucketCount) {
        const double x0d = area.left() + m_hoverBucket * slotWidth;
        const double x1d = x0d + slotWidth;
        const int x0 = static_cast<int>(x0d);
        const int x1 = static_cast<int>(x1d);

        p.setPen(QPen(chartTheme.hoverLine, 1, Qt::DashLine));
        p.drawLine(x0, area.top(), x0, area.bottom());
        p.drawLine(x1, area.top(), x1, area.bottom());

        const int minutes = (m_hoverBucket < m_minutesByBucket.size()) ? m_minutesByBucket[m_hoverBucket] : 0;
        const auto topApps = m_topAppsByBucket.value(m_hoverBucket);
        const int shownTop = qMin(3, topApps.size());
        const int tipHeight = 52 + shownTop * 24;
        QRect tipRect(area.left() + area.width() / 2 - 170, area.top() + 8, 340, tipHeight);
        p.setPen(QPen(chartTheme.tooltipBorder, 1));
        p.setBrush(chartTheme.tooltipBackground);
        p.drawRoundedRect(tipRect.adjusted(0, 0, -1, -1), 12, 12);

        p.setPen(chartTheme.tooltipText);
        QString summary = i18n("chart.total").arg(formatDurationFromMinutes(minutes));
        if (m_hourRangeTooltip) {
            summary += i18n("chart.hour_range")
                           .arg(m_hoverBucket * m_hoursPerBucket)
                           .arg((m_hoverBucket + 1) * m_hoursPerBucket);
        }
        p.drawText(tipRect.adjusted(12, 10, -12, -10), Qt::AlignLeft | Qt::AlignTop, summary);

        int y = tipRect.top() + 34;
        for (int i = 0; i < shownTop; ++i) {
            const QString &appName = topApps[i].first;
            const int appMinutes = topApps[i].second;
            const QRect iconRect(tipRect.left() + 12, y, 16, 16);
            const QIcon icon = m_appIconsByName.value(appName);
            if (!icon.isNull()) {
                icon.paint(&p, iconRect);
            } else {
                p.setBrush(chartTheme.placeholderIcon);
                p.setPen(Qt::NoPen);
                p.drawRoundedRect(iconRect, 3, 3);
                p.setPen(chartTheme.tooltipText);
            }
            p.drawText(tipRect.left() + 34, y + 13,
                       QStringLiteral("%1  %2").arg(appName, formatDurationFromMinutes(appMinutes)));
            y += 24;
        }
    }
}

void HourlyChartWidget::mouseMoveEvent(QMouseEvent *event)
{
    const int nextBucket = hoverBucketAtPosition(event->pos());
    if (nextBucket != m_hoverBucket) {
        m_hoverBucket = nextBucket;
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void HourlyChartWidget::leaveEvent(QEvent *event)
{
    Q_UNUSED(event);
    if (m_hoverBucket != -1) {
        m_hoverBucket = -1;
        update();
    }
}

QRect HourlyChartWidget::chartRect() const
{
    return rect().adjusted(30, 20, -110, -40);
}

int HourlyChartWidget::hoverBucketAtPosition(const QPoint &position) const
{
    const QRect area = chartRect();
    if (!area.contains(position)) {
        return -1;
    }
    const int bucketCount = m_minutesByBucket.isEmpty() ? 1 : m_minutesByBucket.size();
    const double slotWidth = static_cast<double>(area.width()) / bucketCount;
    const int bucket = static_cast<int>((position.x() - area.left()) / slotWidth);
    if (bucket < 0 || bucket >= bucketCount) {
        return -1;
    }
    return bucket;
}
