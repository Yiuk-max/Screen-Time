#pragma once

#include <QHash>
#include <QPixmap>
#include <QRect>
#include <QSize>
#include <QString>
#include <QVector>

class QPainter;

// 柱状图渲染策略：把「一个桶怎么画」从 HourlyChartWidget 里独立出来。
class BarRenderer
{
public:
    virtual ~BarRenderer() = default;

    // minutes    : 实际时长，供 tooltip 使用
    // barMinutes : 用于柱高的时长（日报为两小时平均值）
    virtual void paintBar(QPainter &painter,
                          const QRect &area,
                          int bucketIndex,
                          int bucketCount,
                          int minutes,
                          int barMinutes,
                          int maxMinutes) = 0;

    // 在两个柱子的空隙里画补充素材；gapCount = bucketCount - 1。
    virtual void paintGap(QPainter &painter,
                          const QRect &area,
                          int gapIndex,
                          int gapCount)
    {
        Q_UNUSED(painter);
        Q_UNUSED(area);
        Q_UNUSED(gapIndex);
        Q_UNUSED(gapCount);
    }

    virtual void resetCache() {}
};

// 现有实色圆角柱。
class SolidBarRenderer : public BarRenderer
{
public:
    void paintBar(QPainter &painter,
                  const QRect &area,
                  int bucketIndex,
                  int bucketCount,
                  int minutes,
                  int barMinutes,
                  int maxMinutes) override;
};

// 圣诞素材柱：5 档离散高度 + 按档位随机素材，同一次运行内保持稳定。
class ChristmasBarRenderer : public BarRenderer
{
public:
    explicit ChristmasBarRenderer(quint32 sessionSeed);

    void paintBar(QPainter &painter,
                  const QRect &area,
                  int bucketIndex,
                  int bucketCount,
                  int minutes,
                  int barMinutes,
                  int maxMinutes) override;

    void paintGap(QPainter &painter,
                  const QRect &area,
                  int gapIndex,
                  int gapCount) override;

    void resetCache() override;

private:
    struct Asset {
        QString path;
        QSize size;
    };

    void ensureAssetsLoaded() const;
    const Asset *pickAsset(int level, int bucketIndex) const;
    const Asset *pickFiller(int gapIndex) const;
    QPixmap assetPixmap(const QString &path) const;

    quint32 m_seed = 0;
    mutable bool m_loaded = false;
    mutable QVector<Asset> m_levels[5];
    mutable QVector<Asset> m_fillers;
    mutable QHash<QString, QPixmap> m_pixmapCache;
};
