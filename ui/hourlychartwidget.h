#pragma once

#include <QMap>
#include <QIcon>
#include <QPair>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include <memory>

#include "barrenderer.h"

class HourlyChartWidget : public QWidget
{
    Q_OBJECT

public:
    explicit HourlyChartWidget(QWidget *parent = nullptr);

    void setDailyData(const QVector<int> &minutesByHour,
                      const QMap<int, QVector<QPair<QString, int>>> &topAppsByHour);
    void setChartData(const QVector<int> &minutesByBucket,
                      const QStringList &bucketLabels,
                      const QMap<int, QVector<QPair<QString, int>>> &topAppsByBucket,
                      const QMap<QString, QIcon> &appIconsByName,
                      bool hourRangeTooltip,
                      int fixedMaxMinutes = -1,
                      int tickIntervalMinutes = 30,
                      int hoursPerBucket = 1,
                      const QVector<int> &barMinutesByBucket = {});

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QRect chartRect() const;
    int hoverBucketAtPosition(const QPoint &position) const;
    void rebuildRenderer();

    QVector<int> m_minutesByBucket;
    QVector<int> m_barMinutesByBucket;
    QStringList m_bucketLabels;
    QMap<int, QVector<QPair<QString, int>>> m_topAppsByBucket;
    QMap<QString, QIcon> m_appIconsByName;
    int m_hoverBucket = -1;
    bool m_hourRangeTooltip = false;
    int m_fixedMaxMinutes = -1;
    int m_tickIntervalMinutes = 30;
    int m_hoursPerBucket = 1;
    quint32 m_sessionSeed = 0;
    std::unique_ptr<BarRenderer> m_barRenderer;
};
