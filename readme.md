# Screen Time

[简体中文](#简体中文) · [English](#english)

[![Microsoft Store](https://img.shields.io/badge/Microsoft%20Store-下载安装-0078D4?logo=microsoft)](https://apps.microsoft.com/detail/9N99N8P4VR3H)

> **支持的界面语言 / Supported interface languages**
>
> 简体中文 · 繁體中文 · English · Deutsch · Français · Nederlands · Українська · हिन्दी · Тоҷикӣ

---

## 简体中文

一款使用 Qt 6 开发的 Windows 屏幕使用时间统计工具。它会在本地记录前台应用的使用时长，并提供当天、近七天和 AI 分析报告

### 界面预览

#### 使用统计

![圣诞小镇主题 · 近七天使用统计](./screenshots/usage-weekly.png)

![每日统计与时段详情](./screenshots/usage-daily-hover.png)

#### 主题与强调色

![浅色主题 · 每日统计](./screenshots/usage-daily-light.png)

![浅色主题 + 紫色强调色](./screenshots/usage-daily-accent.png)

#### 设置与 AI 报告

![设置与 AI 配置](./screenshots/setting.png)

![AI 使用报告（可展开）](./screenshots/report.png)

### 功能

- 统计当天和近七天的电脑使用时间
- 按小时或日期显示柱状图，悬停可查看时段总时长和常用应用
- 圣诞小镇主题使用随机圣诞房屋作为柱子，并在柱子间隙随机插入雪人、路灯等小素材
- 汇总应用使用时长，并支持拖动分隔条调整图表与列表区域
- 生成当天或本周的 AI 使用报告，支持导出历史报告
- 支持 DeepSeek / OpenAI 两种服务商，提示词可通过 `prompt.txt` 自定义
- 支持系统托盘、开机自启动，以及启动到托盘或主窗口
- 内置浅色、六套传统色、圣诞小镇、圣诞和随机主题，并可单独选择强调色
- 支持 9 种界面语言，切换后即时刷新，无需重启
- 使用 SQLite 本地保存使用记录和 AI 报告，默认位于 `%LOCALAPPDATA%\ScreenTime\screen_time.db`

> AI 报告需要用户自行填写 DeepSeek 或 OpenAI API Key；报告提示词保存在 `%LOCALAPPDATA%\ScreenTime\prompt.txt`，可直接编辑。
> 圣诞主题柱状图使用的素材内嵌在程序中，源文件位于 `Illustrations/`。

### 系统要求

- Windows 10 或 Windows 11
- 约 100 MB 可用磁盘空间

### 从源码构建

依赖：CMake 3.16+、支持 C++17 的编译器，以及带有 Core、GUI、Widgets、SQL、Charts、SVG、Network 模块的 Qt 6

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="D:/Qt/6.11.1/mingw_64"
cmake --build build
```

也可以直接使用仓库中的 MinGW 预设（已配置为本机的 `D:/Qt/6.11.1/mingw_64` 与 `D:/Qt/Tools/mingw1310_64`）：

```bash
cmake --preset mingw-release
cmake --build --preset mingw-release
```

### 打包

```bat
REM 构建、部署 Qt 依赖并生成全部发布包
deploy-scripts\pack_release.bat

REM 仅生成 MSIX / Microsoft Store 上传包
deploy-scripts\pack_msix.bat
```

产物位于 `release-package/`：

| 产物 | 用途 |
|---|---|
| `ScreenTime_<版本>.zip` | 免安装版本 |
| `ScreenTime_Setup_<版本>.exe` | Inno Setup 安装包 |
| `msix/ScreenTime_<版本>.msix` | MSIX 包 |
| `msix/ScreenTime_<版本>.msixupload` | Microsoft Store 上传包 |

MSIX 身份、签名和旁加载说明见 [installer/msix/README.md](installer/msix/README.md)

### 项目结构

```text
core/            应用跟踪、数据库、自启动和 AI 报告
ui/              主窗口、图表、主题和多语言
Illustrations/   圣诞主题素材（已内嵌进 resources.qrc）
installer/       Inno Setup 与 MSIX 清单
deploy-scripts/  构建及打包脚本
screenshots/     README 界面截图
```

界面实现细节见 [界面实现文档.md](界面实现文档.md)。

---

## English

Screen Time is a Windows usage tracker built with Qt 6. It records foreground application usage locally and provides daily, seven-day, and AI-generated reports.

### Screenshots

#### Usage statistics

![Christmas Village theme · weekly usage](./screenshots/usage-weekly.png)

![Daily usage with hourly details](./screenshots/usage-daily-hover.png)

#### Themes and accent colors

![Light theme · daily usage](./screenshots/usage-daily-light.png)

![Light theme with purple accent](./screenshots/usage-daily-accent.png)

#### Settings and AI reports

![Settings and AI configuration](./screenshots/setting.png)

![AI usage report with expandable cards](./screenshots/report.png)

### Features

- Track total computer usage for today and the last seven days
- Display usage by hour or day in a bar chart
- Hover over a bar to view its total duration and most-used applications
- The Christmas Village theme uses random Christmas houses as bars, with small decorations inserted between them
- View per-application usage and resize the chart and application list with a splitter
- Generate AI reports for today or the current week and export saved reports
- Choose between DeepSeek and OpenAI; customize the prompt through `prompt.txt`
- Run in the system tray and launch automatically into either the tray or main window
- Choose from light, six traditional-color, Christmas Village, Christmas, and random themes, with optional accent colors
- Switch between nine interface languages without restarting the application
- Store usage records and AI reports locally in SQLite at `%LOCALAPPDATA%\ScreenTime\screen_time.db`

> AI reports require a user-provided DeepSeek or OpenAI API key; the prompt can be edited at `%LOCALAPPDATA%\ScreenTime\prompt.txt`. Regular usage tracking works without an internet connection.
> Christmas bar assets are embedded in the executable; source files live in `Illustrations/`.

### System requirements

- Windows 10 or Windows 11
- Approximately 100 MB of available disk space

### Build from source

Requirements: CMake 3.16+, a C++17-compatible compiler, and Qt 6 with the Core, GUI, Widgets, SQL, Charts, SVG, and Network modules.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="D:/Qt/6.11.1/mingw_64"
cmake --build build
```

You can also use the included MinGW presets, which already point at `D:/Qt/6.11.1/mingw_64` and `D:/Qt/Tools/mingw1310_64` on the development machine. Update `CMakePresets.json` if your Qt is installed elsewhere:

```bash
cmake --preset mingw-release
cmake --build --preset mingw-release
```

### Packaging

```bat
REM Build, deploy Qt dependencies, and create every release package
deploy-scripts\pack_release.bat

REM Create only the MSIX and Microsoft Store upload packages
deploy-scripts\pack_msix.bat
```

Generated files are placed in `release-package/`:

| Artifact | Purpose |
|---|---|
| `ScreenTime_<version>.zip` | Portable package |
| `ScreenTime_Setup_<version>.exe` | Inno Setup installer |
| `msix/ScreenTime_<version>.msix` | MSIX package |
| `msix/ScreenTime_<version>.msixupload` | Microsoft Store upload package |

See [installer/msix/README.md](installer/msix/README.md) for MSIX identity, signing, and sideloading instructions.

### Project structure

```text
core/           Tracking, database, startup, and AI reporting
ui/             Main window, charts, themes, and localization
Illustrations/  Christmas theme assets (embedded via resources.qrc)
installer/      Inno Setup and MSIX manifests
deploy-scripts/ Build and packaging scripts
screenshots/    README screenshots
```

See [界面实现文档.md](界面实现文档.md) for UI implementation details.
