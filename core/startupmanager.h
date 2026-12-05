#ifndef STARTUPMANAGER_H
#define STARTUPMANAGER_H

#include <QString>

class StartupManager {
public:
  static bool isAutoStartEnabled();
  static bool setAutoStartEnabled(bool enabled);
  static bool launchedByAutoStart();

  // WinRT 辅助程序入口点，供打包后的（MSIX）版本使用
  // 它运行在一个生命周期较短的子进程中，
  // 因此，即使 StartupTask 激活失败，也不会导致主应用程序崩溃
  static int runWinRtHelper(const QString &operation);

private:
  StartupManager() = delete;
};

#endif 
