#include <QApplication>
#include <QSettings>

#include "core/database.h"
#include "core/startupmanager.h"
#include "core/tracker.h"
#include "ui/i18n/translationmanager.h"
#include "ui/mainwindow.h"
#include "ui/theme/thememanager.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

int main(int argc, char *argv[]) {
#ifdef Q_OS_WIN
  // WinRT 启动切换助手，立即退出
  // 因此，启动任务激活错误无法导致主应用崩溃
  {
    const QString commandLine = QString::fromWCharArray(GetCommandLineW());
    const QString flag = QStringLiteral("--winrt-helper");
    const int pos = commandLine.indexOf(flag);//--winrt-helper索引位置
    if (pos >= 0) {
      const QString rest = commandLine.mid(pos + flag.size()).trimmed();
      const int space = rest.indexOf(QLatin1Char(' '));
      const QString operation = (space >= 0 ? rest.left(space) : rest).trimmed();
      return StartupManager::runWinRtHelper(operation);
    }
  }
#endif

  QApplication app(argc, argv);
  app.setOrganizationName(QStringLiteral("ScreenTime"));
  app.setApplicationName(QStringLiteral("ScreenTime"));
  app.setQuitOnLastWindowClosed(false);

  // 在进行大量初始化之前捕获启动来源；启动 MSIX StartupTask 的系统进程可能存在时间很短
  const bool launchedByAutoStart = StartupManager::launchedByAutoStart();

  ThemeManager::instance().applyTo(&app);
  TranslationManager::instance();

  Database database;
  database.init();

  Tracker tracker(&database);
  tracker.start();
  QObject::connect(&app, &QCoreApplication::aboutToQuit, &tracker, &Tracker::stop);

  MainWindow window(&database);
  QSettings settings(QStringLiteral("ScreenTime"),QStringLiteral("ScreenTime"));
  
  // 如果是开机自启动 && 设置了开机自启动模式是托盘 就启动到托盘
  const bool startInTray = launchedByAutoStart && settings.value(QStringLiteral("startup/launch_mode"),
                                                  QStringLiteral("tray")).toString() == QStringLiteral("tray");

  if (startInTray) {
    window.hide();
  } else {
    window.show();
  }

  return app.exec();
}
