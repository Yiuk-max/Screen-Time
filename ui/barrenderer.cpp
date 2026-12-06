#include "barrenderer.h"

#include "theme/thememanager.h"

#include <climits>

#include <QDir>
#include <QImageReader>
#include <QPainter>
#include <QtGlobal>

namespace {

constexpr int kLevelCount = 5;

// 素材缺失时的兜底：用主题图表色画实色柱。
void paintSolidBar(QPainter &painter, const QRect &area, int bucketIndex,
                   int bucketCount, int minutes, int maxMinutes)
{
    if (minutes <= 0 || maxMinutes <= 0 || bucketCount <= 0) {
        return;
    }

    const ChartTokens &chart = ThemeManager::instance().theme().colors.chart;
    const double slotWidth = static_cast<double>(area.width()) / bucketCount;
    const double ratio = qMin(1.0, static_cast<double>(minutes) / maxMinutes);
    const int barHeight = static_cast<int>(ratio * area.height());
    const int x = area.left() + static_cast<int>(bucketIndex * slotWidth + slotWidth * 0.2);
    const int w = qMax(6, static_cast<int>(slotWidth * 0.6));
    const int y = area.bottom() - barHeight + 1;

    painter.setPen(Qt::NoPen);
    painter.setBrush(chart.bar);
    painter.drawRoundedRect(QRect(x, y, w, qMax(1, barHeight)), 3, 3);
}

} // namespace

void SolidBarRenderer::paintBar(QPainter &painter, const QRect &area,
                                int bucketIndex, int bucketCount, int minutes,
                                int barMinutes, int maxMinutes)
{
    Q_UNUSED(minutes);
    paintSolidBar(painter, area, bucketIndex, bucketCount, barMinutes, maxMinutes);
}

ChristmasBarRenderer::ChristmasBarRenderer(quint32 sessionSeed)
    : m_seed(sessionSeed)
{
}

void ChristmasBarRenderer::ensureAssetsLoaded() const
{
    if (m_loaded) {
        return;
    }
    m_loaded = true;

    const auto loadAssets = [](const QString &dirPath) {
        QVector<Asset> assets;
        const QDir dir(dirPath);
        const QStringList files = dir.entryList({QStringLiteral("*.png")}, QDir::Files);
        for (const QString &file : files) {
            const QString path = dir.absoluteFilePath(file);
            QImageReader reader(path);
            const QSize size = reader.size();
            if (size.isValid() && size.height() > 0) {
                assets.append({path, size});
            }
        }
        return assets;
    };

    // 柱子：只使用房屋/建筑。
    const QVector<Asset> bars = loadAssets(QStringLiteral(":/christmas-bars"));
    if (!bars.isEmpty()) {
        int minHeight = INT_MAX;
        int maxHeight = 0;
        for (const Asset &asset : bars) {
            minHeight = qMin(minHeight, asset.size.height());
            maxHeight = qMax(maxHeight, asset.size.height());
        }

        const int span = qMax(1, maxHeight - minHeight + 1);
        for (const Asset &asset : bars) {
            int level = (asset.size.height() - minHeight) * kLevelCount / span + 1;
            level = qBound(1, level, kLevelCount);
            m_levels[level - 1].append(asset);
        }
    }

    // 间隙补充素材：雪人、路灯、小树、灌木等。
    m_fillers = loadAssets(QStringLiteral(":/christmas-fillers"));
}

const ChristmasBarRenderer::Asset *ChristmasBarRenderer::pickAsset(int level,
                                                                  int bucketIndex) const
{
    // 从当前档位向两侧找最近的非空档位。
    const QVector<Asset> *pool = nullptr;
    for (int delta = 0; delta < kLevelCount && !pool; ++delta) {
        const int lower = level - 1 - delta;
        const int upper = level - 1 + delta;
        if (lower >= 0 && !m_levels[lower].isEmpty()) {
            pool = &m_levels[lower];
        } else if (upper < kLevelCount && !m_levels[upper].isEmpty()) {
            pool = &m_levels[upper];
        }
    }
    if (!pool) {
        return nullptr;
    }

    const quint32 hash = m_seed
                         ^ (static_cast<quint32>(bucketIndex) * 2654435761u)
                         ^ (static_cast<quint32>(level) * 2246822519u);
    return &pool->at(hash % static_cast<quint32>(pool->size()));
}

QPixmap ChristmasBarRenderer::assetPixmap(const QString &path) const
{
    const auto it = m_pixmapCache.constFind(path);
    if (it != m_pixmapCache.constEnd()) {
        return it.value();
    }
    QPixmap pixmap(path);
    m_pixmapCache.insert(path, pixmap);
    return pixmap;
}

void ChristmasBarRenderer::paintBar(QPainter &painter, const QRect &area,
                                    int bucketIndex, int bucketCount, int minutes,
                                    int barMinutes, int maxMinutes)
{
    Q_UNUSED(minutes);

    if (barMinutes <= 0 || maxMinutes <= 0 || bucketCount <= 0) {
        return;
    }

    ensureAssetsLoaded();

    const double ratio = qMin(1.0, static_cast<double>(barMinutes) / maxMinutes);
    const int level = qBound(1, qRound(ratio * kLevelCount), kLevelCount);
    const Asset *asset = pickAsset(level, bucketIndex);
    if (!asset) {
        paintSolidBar(painter, area, bucketIndex, bucketCount, barMinutes, maxMinutes);
        return;
    }

    const QPixmap pixmap = assetPixmap(asset->path);
    if (pixmap.isNull()) {
        paintSolidBar(painter, area, bucketIndex, bucketCount, barMinutes, maxMinutes);
        return;
    }

    const double slotWidth = static_cast<double>(area.width()) / bucketCount;
    const int levelHeight = qMax(1, area.height() * level / kLevelCount);
    const int maxWidth = qMax(1, static_cast<int>(slotWidth * 0.80));

    QSize target = pixmap.size();
    target.scale(QSize(maxWidth, levelHeight), Qt::KeepAspectRatio);
    if (target.isEmpty()) {
        return;
    }

    const int centerX = area.left() + static_cast<int>((bucketIndex + 0.5) * slotWidth);
    const int x = centerX - target.width() / 2;
    const int y = area.bottom() - target.height() + 1;

    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.drawPixmap(QRect(x, y, target.width(), target.height()), pixmap);
}

void ChristmasBarRenderer::resetCache()
{
    m_pixmapCache.clear();
}

const ChristmasBarRenderer::Asset *ChristmasBarRenderer::pickFiller(int gapIndex) const
{
    if (m_fillers.isEmpty()) {
        return nullptr;
    }

    // +1 表示「空」也是一种随机结果。
    const quint32 hash = m_seed
                         ^ (static_cast<quint32>(gapIndex) * 2246822519u)
                         ^ 0x9e3779b9u;
    const int choice = static_cast<int>(hash % static_cast<quint32>(m_fillers.size() + 1));
    if (choice >= m_fillers.size()) {
        return nullptr;
    }
    return &m_fillers.at(choice);
}

void ChristmasBarRenderer::paintGap(QPainter &painter, const QRect &area,
                                    int gapIndex, int gapCount)
{
    if (gapCount <= 0) {
        return;
    }

    ensureAssetsLoaded();

    const Asset *filler = pickFiller(gapIndex);
    if (!filler) {
        return;
    }

    const QPixmap pixmap = assetPixmap(filler->path);
    if (pixmap.isNull()) {
        return;
    }

    const double slotWidth = static_cast<double>(area.width()) / (gapCount + 1);
    const double centerX = area.left() + (gapIndex + 1) * slotWidth;
    const int boxWidth = qMax(1, static_cast<int>(slotWidth * 0.55));
    const int boxHeight = qMax(1, area.height() * 24 / 100);

    QSize target = pixmap.size();
    target.scale(QSize(boxWidth, boxHeight), Qt::KeepAspectRatio);
    if (target.isEmpty()) {
        return;
    }

    const int x = static_cast<int>(centerX) - target.width() / 2;
    const int y = area.bottom() - target.height() + 1;

    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.drawPixmap(QRect(x, y, target.width(), target.height()), pixmap);
}
