#include "thememanager.h"

#include "themestyles.h"

#include <QApplication>
#include <QRandomGenerator>
#include <QSettings>
#include <QStyle>
#include <QWidget>

namespace {

ThemePalette makePalette(bool dark,
                         const QColor &background,
                         const QColor &sidebar,
                         const QColor &surface,
                         const QColor &elevatedSurface,
                         const QColor &textPrimary,
                         const QColor &textSecondary,
                         const QColor &textMuted,
                         const QColor &border,
                         const QColor &divider,
                         const AccentPalette &accent,
                         const QColor &success,
                         const QColor &warning,
                         const QColor &error,
                         const QColor &info,
                         const QColor &link,
                         const QColor &linkHover)
{
    ThemePalette p;
    p.dark = dark;
    p.background = background;
    p.sidebar = sidebar;
    p.surface = surface;
    p.elevatedSurface = elevatedSurface;
    p.textPrimary = textPrimary;
    p.textSecondary = textSecondary;
    p.textMuted = textMuted;
    p.border = border;
    p.divider = divider;
    p.accent = accent;
    p.success = success;
    p.warning = warning;
    p.error = error;
    p.info = info;
    p.link = link;
    p.linkHover = linkHover;
    return p;
}

// 由单个基色推导完整强调色板（hover / pressed / 文字色）。
AccentPalette accentFromBase(const QColor &base)
{
    AccentPalette p;
    p.accent = base;
    p.accentHover = blendColor(base, QColor(255, 255, 255), 48);
    p.accentPressed = blendColor(base, QColor(0, 0, 0), 48);
    p.accentText = isLightColor(base) ? QColor(26, 26, 26) : QColor(255, 255, 255);
    p.gradientEnd = p.accentHover;
    return p;
}

// 中国传统色「纸白 + 墨色」主题：浅色纸底 + 主色强调。
ThemePalette makePaperTheme(const QColor &paper, const QColor &ink)
{
    ThemePalette p;
    p.dark = false;
    p.background = paper;
    p.sidebar = blendColor(paper, ink, 24);
    p.surface = QColor(255, 255, 255);
    p.elevatedSurface = QColor(255, 255, 255);

    const QColor textBase = blendColor(ink, QColor(24, 24, 24), 170);
    p.textPrimary = textBase;
    p.textSecondary = blendColor(textBase, paper, 88);
    p.textMuted = blendColor(textBase, paper, 150);

    p.border = blendColor(paper, ink, 36);
    p.divider = blendColor(paper, ink, 20);

    p.accent = accentFromBase(ink);
    p.link = ink;
    p.linkHover = blendColor(ink, QColor(255, 255, 255), 40);

    p.success = QColor(QStringLiteral("#2E7D46"));
    p.warning = QColor(QStringLiteral("#B26A00"));
    p.error = QColor(QStringLiteral("#C0392B"));
    p.info = QColor(QStringLiteral("#1565C0"));
    return p;
}

// 圣诞主题色板：圣诞小镇 / 圣诞 两份主题共用同一套颜色。
ThemePalette makeChristmasPalette()
{
    ThemePalette p;
    p.dark = false;

    // 背景
    p.background = QColor(QStringLiteral("#F7F0E7"));
    p.sidebar = QColor(QStringLiteral("#EFE3D8"));
    p.surface = QColor(QStringLiteral("#FFFCF7"));
    p.elevatedSurface = QColor(QStringLiteral("#FFFFFF"));

    // 文字
    p.textPrimary = QColor(QStringLiteral("#49342F"));
    p.textSecondary = QColor(QStringLiteral("#806B61"));
    p.textMuted = QColor(QStringLiteral("#A7958B"));

    // 线条
    p.border = QColor(QStringLiteral("#E7D3C7"));
    p.divider = QColor(QStringLiteral("#EADFD5"));

    // 强调色
    p.accent.accent = QColor(QStringLiteral("#A61925"));
    p.accent.accentHover = QColor(QStringLiteral("#BD2935"));
    p.accent.accentPressed = QColor(QStringLiteral("#80131D"));
    p.accent.accentText = QColor(QStringLiteral("#FFFFFF"));
    p.accent.gradientEnd = QColor(QStringLiteral("#D04445"));

    // 状态色
    p.success = QColor(QStringLiteral("#246B45"));
    p.warning = QColor(QStringLiteral("#C58A36"));
    p.error = QColor(QStringLiteral("#B32632"));
    p.info = QColor(QStringLiteral("#668FA5"));

    // 链接与图表（图表/进度条主色用松针绿）
    p.link = QColor(QStringLiteral("#A61925"));
    p.linkHover = QColor(QStringLiteral("#BD2935"));
    p.chartBar = QColor(QStringLiteral("#246B45"));
    p.chartBarEnd = QColor(QStringLiteral("#47976A"));

    return p;
}

QVector<ThemeDefinition> builtinThemes()
{
    QVector<ThemeDefinition> themes;

    // ── 浅色 ──────────────────────────────────────────────────────
    {
        ThemeDefinition def;
        def.id = QStringLiteral("light");
        def.name = QStringLiteral("浅色");
        def.description = QStringLiteral("中性灰白，适合日间使用");
        def.palette = makePalette(
            /*dark*/ false,
            QColor(QStringLiteral("#F5F6F8")), QColor(QStringLiteral("#ECEEF2")),
            QColor(QStringLiteral("#FFFFFF")), QColor(QStringLiteral("#FFFFFF")),
            QColor(QStringLiteral("#1A1D23")), QColor(QStringLiteral("#5A6069")),
            QColor(QStringLiteral("#8B919B")), QColor(QStringLiteral("#E1E4E9")),
            QColor(QStringLiteral("#EDEFF2")),
            ThemeManager::accentPalette(AccentColor::Blue),
            QColor(QStringLiteral("#16A34A")), QColor(QStringLiteral("#D97706")),
            QColor(QStringLiteral("#DC2626")), QColor(QStringLiteral("#0284C7")),
            QColor(QStringLiteral("#2563EB")), QColor(QStringLiteral("#1D4ED8")));
        themes.append(def);
    }

    // ── 中国传统色：纸白底色 + 主色 ───────────────────────────
    struct PaperTheme {
        const char *id;
        QString name;
        QString description;
        QString paper;
        QString ink;
    };
    const PaperTheme paperThemes[] = {
        {"iris",     QStringLiteral("鸢尾蓝"), QStringLiteral("宣纸白 · 鸢尾蓝"), QStringLiteral("#F9F2E0"), QStringLiteral("#1660AB")},
        {"amaranth", QStringLiteral("苋菜红"), QStringLiteral("石蕊红 · 苋菜红"), QStringLiteral("#F7ECE7"), QStringLiteral("#A61B29")},
        {"mushroom", QStringLiteral("蕈紫"),   QStringLiteral("豆汁黄 · 蕈紫"),   QStringLiteral("#FAFBE6"), QStringLiteral("#A48CE6")},
        {"scallion", QStringLiteral("葱油绿"), QStringLiteral("海天蓝 · 葱油绿"), QStringLiteral("#C6E6E8"), QStringLiteral("#373834")},
        {"alum",     QStringLiteral("青矾绿"), QStringLiteral("芡食白 · 青矾绿"), QStringLiteral("#F5F4F7"), QStringLiteral("#2C9678")},
        {"plum",     QStringLiteral("紫幽兰"), QStringLiteral("烟雨白 · 紫幽兰"), QStringLiteral("#E3E3E5"), QStringLiteral("#707899")},
    };
    for (const PaperTheme &entry : paperThemes) {
        ThemeDefinition def;
        def.id = QString::fromUtf8(entry.id);
        def.name = entry.name;
        def.description = entry.description;
        def.palette = makePaperTheme(QColor(entry.paper), QColor(entry.ink));
        themes.append(def);
    }

    // ── 圣诞小镇 / 圣诞：同一套圣诞色板的两个主题 ──────────
    {
        ThemeDefinition def;
        def.id = QStringLiteral("christmas-village");
        def.name = QStringLiteral("圣诞小镇");
        def.description = QStringLiteral("圣诞红 · 松针绿 · 奶油白");
        def.barAssetSet = QStringLiteral("christmas");
        def.palette = makeChristmasPalette();
        themes.append(def);
    }
    {
        ThemeDefinition def;
        def.id = QStringLiteral("christmas");
        def.name = QStringLiteral("圣诞");
        def.description = QStringLiteral("圣诞红 · 松针绿 · 奶油白");
        def.palette = makeChristmasPalette();
        themes.append(def);
    }

    // ── 随机：仅作为一个选项，实际主题由 resolve() 随机挑选 ──
    {
        ThemeDefinition def;
        def.id = QStringLiteral("random");
        def.name = QStringLiteral("随机");
        def.description = QStringLiteral("每次启动随机选择一个主题");
        themes.append(def);
    }

    return themes;
}

QString randomThemeId(const QVector<ThemeDefinition> &definitions)
{
    QStringList ids;
    for (const ThemeDefinition &definition : definitions) {
        if (definition.id != QStringLiteral("random")) {
            ids.append(definition.id);
        }
    }
    if (ids.isEmpty()) {
        return QStringLiteral("light");
    }
    return ids.at(QRandomGenerator::global()->bounded(ids.size()));
}

} // namespace

// ═══════════════════════════════════════════════════════════════════
//  Accent palettes
// ═══════════════════════════════════════════════════════════════════
AccentPalette ThemeManager::accentPalette(AccentColor accent)
{
    AccentPalette p;
    switch (accent) {
    case AccentColor::Purple:
        p.accent = QColor(QStringLiteral("#8B5CF6"));
        p.accentHover = QColor(QStringLiteral("#A78BFA"));
        p.accentPressed = QColor(QStringLiteral("#7C3AED"));
        p.accentText = QColor(QStringLiteral("#FFFFFF"));
        p.gradientEnd = QColor(QStringLiteral("#3B82F6"));
        break;
    case AccentColor::Blue:
        p.accent = QColor(QStringLiteral("#3B82F6"));
        p.accentHover = QColor(QStringLiteral("#60A5FA"));
        p.accentPressed = QColor(QStringLiteral("#2563EB"));
        p.accentText = QColor(QStringLiteral("#FFFFFF"));
        p.gradientEnd = QColor(QStringLiteral("#22D3EE"));
        break;
    case AccentColor::Orange:
        p.accent = QColor(QStringLiteral("#F59E0B"));
        p.accentHover = QColor(QStringLiteral("#FBBF24"));
        p.accentPressed = QColor(QStringLiteral("#D97706"));
        p.accentText = QColor(QStringLiteral("#451A03"));
        p.gradientEnd = QColor(QStringLiteral("#EF4444"));
        break;
    case AccentColor::Theme:
        // 调用方（buildTheme）会忽略覆盖；这里给出一个中性兜底。
        p.accent = QColor(QStringLiteral("#3B82F6"));
        p.accentHover = QColor(QStringLiteral("#60A5FA"));
        p.accentPressed = QColor(QStringLiteral("#2563EB"));
        p.accentText = QColor(QStringLiteral("#FFFFFF"));
        p.gradientEnd = QColor(QStringLiteral("#22D3EE"));
        break;
    }
    return p;
}

QString ThemeManager::accentName(AccentColor accent)
{
    switch (accent) {
    case AccentColor::Theme:  return QStringLiteral("跟随主题");
    case AccentColor::Purple: return QStringLiteral("紫色");
    case AccentColor::Blue:   return QStringLiteral("蓝色");
    case AccentColor::Orange: return QStringLiteral("橙色");
    }
    return QStringLiteral("跟随主题");
}

// ═══════════════════════════════════════════════════════════════════
//  Singleton
// ═══════════════════════════════════════════════════════════════════
ThemeManager &ThemeManager::instance()
{
    static ThemeManager manager;
    return manager;
}

ThemeManager::ThemeManager()
{
    for (const ThemeDefinition &definition : builtinThemes()) {
        registerTheme(definition);
    }

    QSettings settings(QStringLiteral("ScreenTime"), QStringLiteral("ScreenTime"));

    m_themeId = settings.value(QStringLiteral("ui/theme"), QStringLiteral("light")).toString();
    // 已移除的主题（跟随系统 / 深色 / 极夜极光等）统一回退到浅色。
    if (m_themeId == QStringLiteral("default")
        || m_themeId == QStringLiteral("system")
        || m_themeId == QStringLiteral("dark")
        || m_themeId == QStringLiteral("aurora")
        || m_themeId == QStringLiteral("transparent")) {
        m_themeId = QStringLiteral("light");
        settings.setValue(QStringLiteral("ui/theme"), m_themeId);
    }

    const QString accentValue =
        settings.value(QStringLiteral("ui/accent"), QStringLiteral("theme")).toString();
    if (accentValue == QStringLiteral("purple")) {
        m_accent = AccentColor::Purple;
    } else if (accentValue == QStringLiteral("blue")) {
        m_accent = AccentColor::Blue;
    } else if (accentValue == QStringLiteral("orange")) {
        m_accent = AccentColor::Orange;
    } else {
        m_accent = AccentColor::Theme;
    }

    bool found = false;
    for (const ThemeDefinition &definition : m_definitions) {
        if (definition.id == m_themeId) {
            found = true;
            break;
        }
    }
    if (!found) {
        m_themeId = QStringLiteral("light");
        settings.setValue(QStringLiteral("ui/theme"), m_themeId);
    }

    // “随机”主题：每次启动选一个具体主题，本次运行内保持不变。
    m_resolvedThemeId = m_themeId == QStringLiteral("random")
                            ? randomThemeId(m_definitions)
                            : m_themeId;

    resolve();
}

// ═══════════════════════════════════════════════════════════════════
//  Registration / query
// ═══════════════════════════════════════════════════════════════════
void ThemeManager::registerTheme(const ThemeDefinition &definition)
{
    for (int i = 0; i < m_definitions.size(); ++i) {
        if (m_definitions[i].id == definition.id) {
            m_definitions[i] = definition;
            return;
        }
    }
    m_definitions.append(definition);
}

ThemeOption ThemeManager::optionFor(const ThemeDefinition &definition) const
{
    ThemeOption option;
    option.id = definition.id;
    option.name = definition.name;
    option.description = definition.description;
    return option;
}

QVector<ThemeOption> ThemeManager::themeOptions() const
{
    QVector<ThemeOption> options;
    options.reserve(m_definitions.size());
    for (const ThemeDefinition &definition : m_definitions) {
        options.append(optionFor(definition));
    }
    return options;
}

QVector<AccentOption> ThemeManager::accentOptions() const
{
    return {
        {AccentColor::Theme,  QStringLiteral("theme"),  accentName(AccentColor::Theme)},
        {AccentColor::Purple, QStringLiteral("purple"), accentName(AccentColor::Purple)},
        {AccentColor::Blue,   QStringLiteral("blue"),   accentName(AccentColor::Blue)},
        {AccentColor::Orange, QStringLiteral("orange"), accentName(AccentColor::Orange)},
    };
}

// ═══════════════════════════════════════════════════════════════════
//  Switching
// ═══════════════════════════════════════════════════════════════════
bool ThemeManager::setTheme(const QString &id)
{
    if (id == m_themeId) {
        return false;
    }

    bool found = false;
    for (const ThemeDefinition &definition : m_definitions) {
        if (definition.id == id) {
            found = true;
            break;
        }
    }
    if (!found) {
        return false;
    }

    m_themeId = id;
    m_resolvedThemeId = id == QStringLiteral("random")
                            ? randomThemeId(m_definitions)
                            : id;
    QSettings settings(QStringLiteral("ScreenTime"), QStringLiteral("ScreenTime"));
    settings.setValue(QStringLiteral("ui/theme"), id);

    resolve();
    applyCurrent();
    emit themeChanged(m_theme);
    return true;
}

bool ThemeManager::setAccent(AccentColor accent)
{
    if (accent == m_accent) {
        return false;
    }
    m_accent = accent;

    QSettings settings(QStringLiteral("ScreenTime"), QStringLiteral("ScreenTime"));
    QString value = QStringLiteral("theme");
    switch (accent) {
    case AccentColor::Purple: value = QStringLiteral("purple"); break;
    case AccentColor::Blue:   value = QStringLiteral("blue");   break;
    case AccentColor::Orange: value = QStringLiteral("orange"); break;
    case AccentColor::Theme:  value = QStringLiteral("theme");  break;
    }
    settings.setValue(QStringLiteral("ui/accent"), value);

    resolve();
    applyCurrent();
    emit themeChanged(m_theme);
    return true;
}

// ═══════════════════════════════════════════════════════════════════
//  Application
// ═══════════════════════════════════════════════════════════════════
void ThemeManager::applyTo(QApplication *app)
{
    m_app = app;
    applyCurrent();
}

void ThemeManager::repolish(QWidget *widget) const
{
    if (!widget) {
        return;
    }
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

// ═══════════════════════════════════════════════════════════════════
//  Resolution
// ═══════════════════════════════════════════════════════════════════
void ThemeManager::resolve()
{
    const QString targetId = (m_themeId == QStringLiteral("random"))
                                 ? m_resolvedThemeId
                                 : m_themeId;

    const ThemeDefinition *definition = nullptr;
    for (const ThemeDefinition &candidate : m_definitions) {
        if (candidate.id == targetId) {
            definition = &candidate;
            break;
        }
    }
    if (!definition) {
        for (const ThemeDefinition &candidate : m_definitions) {
            if (candidate.id == QStringLiteral("light")) {
                definition = &candidate;
                break;
            }
        }
    }
    if (!definition) {
        return;
    }

    const AccentPalette palette = accentPalette(m_accent);
    const AccentPalette *override = (m_accent == AccentColor::Theme) ? nullptr : &palette;
    m_theme = buildTheme(*definition, override);
}

void ThemeManager::applyCurrent()
{
    if (!m_app) {
        return;
    }
    m_app->setPalette(ThemeStyles::palette(m_theme));
    m_app->setStyleSheet(ThemeStyles::globalStyleSheet(m_theme));
}
