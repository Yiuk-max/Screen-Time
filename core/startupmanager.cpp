#include "startupmanager.h"

#include <QCoreApplication>
#include <QtGlobal>

#ifdef Q_OS_WIN
#include <windows.h>
#include <appmodel.h>
#include <tlhelp32.h>

#ifdef SCREENTIME_USE_CPPWINRT
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.ApplicationModel.h>
#endif

#include <QDir>
#include <QSettings>
#include <QStringList>
#include <string>

#ifndef APPMODEL_ERROR_NO_PACKAGE
#define APPMODEL_ERROR_NO_PACKAGE 15700L
#endif

namespace {

constexpr wchar_t kStartupTaskId[] = L"ScreenTimeStartupTask";// 自启动任务的"身份证号"

const QString kHelperFlag = QStringLiteral("--winrt-helper");   //子进程参数
constexpr DWORD kHelperTimeoutMs = 5000;                        //子进程等待超时时间，单位为毫秒
constexpr DWORD kHelperTimeoutExit = 0xFFFFFFFFu;               //子进程超时退出码
//子进程退出码定义：
constexpr int kHelperOk = 0;
constexpr int kHelperError = 1;
constexpr int kHelperEnabled = 10;
constexpr int kHelperDisabled = 11;
constexpr int kHelperDisabledByUser = 12;
constexpr int kHelperDisabledByPolicy = 13;


//parentProcessId + processImageName -> parentLooksLikeUserLaunch

bool isPackaged()
{   //区分是否是MSIX打包的应用程序，MSIX打包的应用程序会有一个PackageFullName
    UINT32 length = 0;
    return GetCurrentPackageFullName(&length, nullptr) != APPMODEL_ERROR_NO_PACKAGE;
}
//exe版本开机自启动注册表写入
QSettings runKey()
{
    return QSettings(
        QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
        QSettings::NativeFormat);//HKEY_CURRENT_USER = 只对当前用户生效（不用管理员权限）
}
//启动winrt子进程，完成开机自启动的查询、启用、禁用操作
bool runHelperProcess(const QString &operation, DWORD *exitCode)
{   //获取当前应用程序的路径，并构造命令行参数，启动子进程执行操作
    const QString exePath = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
    const QString commandLine =
        QStringLiteral("\"%1\" %2 %3").arg(exePath, kHelperFlag, operation);
    std::wstring command = commandLine.toStdWString();

    STARTUPINFOW startupInfo;//启动参数结构体
    ZeroMemory(&startupInfo, sizeof(startupInfo));
    startupInfo.cb = sizeof(startupInfo);

    PROCESS_INFORMATION processInfo;
    ZeroMemory(&processInfo, sizeof(processInfo));
    //再启动一个自己，带 CREATE_NO_WINDOW（不弹窗口）
    LPWSTR commandLineBuffer = command.empty() ? nullptr : &command[0];
    if (!CreateProcessW(nullptr, commandLineBuffer, nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                        nullptr, nullptr, &startupInfo, &processInfo)) {
        return false;
    }
    //最多等待5秒钟，获取子进程的退出码，如果超时则强制终止子进程
    DWORD code = kHelperTimeoutExit;
    if (WaitForSingleObject(processInfo.hProcess, kHelperTimeoutMs) == WAIT_OBJECT_0) {
        GetExitCodeProcess(processInfo.hProcess, &code);
    } else {
        TerminateProcess(processInfo.hProcess, kHelperTimeoutExit);
    }

    CloseHandle(processInfo.hThread);
    CloseHandle(processInfo.hProcess);
    *exitCode = code;
    return true;
}

// MSIX 启动任务激活没有命令行标记，不能通过主 Qt 进程中的 WinRT 来检查
// 可以通过父进程来推断：交互式启动来自资源管理器/开始菜单/终端
// 而启动任务是由系统服务（如 sihost 或 svchost）启动的。
//MSIX 自启动没有命令行标记，倒推看（父进程）是谁
DWORD parentProcessId()
{
    const DWORD self = GetCurrentProcessId();
    // 枚举系统里所有进程，找到"我自己的记录"，读出我的父进程 ID
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }

    PROCESSENTRY32W entry;
    ZeroMemory(&entry, sizeof(entry));
    entry.dwSize = sizeof(entry);

    DWORD parent = 0;
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (entry.th32ProcessID == self) {
                parent = entry.th32ParentProcessID;
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return parent;
}

QString processImageName(DWORD pid)
{
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) {
        return QString();
    }

    wchar_t buffer[MAX_PATH] = {0};//路径缓冲区
    DWORD size = MAX_PATH;
    QString name;
    //查询指定进程的可执行文件完整路径
    if (QueryFullProcessImageNameW(process, 0, buffer, &size)) {
        name = QString::fromWCharArray(buffer);
        const int slash = name.lastIndexOf(QLatin1Char('\\'));//截取名字
        if (slash >= 0) {
            name = name.mid(slash + 1);//找最后的文件名
        }
        name = name.toLower();
    }
    CloseHandle(process);
    return name;
}

bool parentLooksLikeUserLaunch()
{
    //如果父进程是 explorer.exe、cmd.exe 这些 → 说明是用户手动点的（双击、开始菜单、终端启动）
    //如果父进程是 sihost.exe、svchost.exe 这类系统服务 → 说明是系统开机时自动拉起的
    const DWORD parent = parentProcessId();
    if (!parent) {
        return false;
    }

    const QString name = processImageName(parent);
    static const QStringList shellParents = {
        QStringLiteral("explorer.exe"),
        QStringLiteral("cmd.exe"),
        QStringLiteral("powershell.exe"),
        QStringLiteral("pwsh.exe"),
        QStringLiteral("windowsterminal.exe"),
        QStringLiteral("wt.exe"),
        QStringLiteral("openconsole.exe"),
        QStringLiteral("conhost.exe"),
        QStringLiteral("devenv.exe"),
        QStringLiteral("code.exe"),
        QStringLiteral("startmenuexperiencehost.exe"),
    };
    return shellParents.contains(name);
}

} // namespace
#endif // Q_OS_WIN

//查询是否已经设置开机自启动
bool StartupManager::isAutoStartEnabled()
{
#ifdef Q_OS_WIN
    if (isPackaged()) {//MSIX版本
        DWORD code = kHelperTimeoutExit;
        if (runHelperProcess(QStringLiteral("query"), &code)) {
            if (code == kHelperEnabled) {
                return true;
            }
            if (code == kHelperDisabled || code == kHelperDisabledByUser ||
                code == kHelperDisabledByPolicy) {
                return false;
            }
        }
        // 清单声明任务已启用，因此假设已经启用
        return true;
    }

    return runKey().contains(QStringLiteral("ScreenTime"));
#else
    return false;
#endif
}

//设置开机自启动
bool StartupManager::setAutoStartEnabled(bool enabled)
{
#ifdef Q_OS_WIN
    //MSIX版本开机自启动由WinRT子进程处理，exe版本开机自启动由注册表处理
    if (isPackaged()) {
        DWORD code = kHelperTimeoutExit;
        if (!runHelperProcess(enabled ? QStringLiteral("enable") : QStringLiteral("disable"),
                              &code)) {
            return false;
        }
        return code == kHelperOk;// 退出码 0 才算成功
    }
    //exe版本开机自启动注册表写入
    QSettings key = runKey();
    if (enabled) {
        const QString appPath = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
        key.setValue(QStringLiteral("ScreenTime"),
                     QStringLiteral("\"%1\" --autostart").arg(appPath));
    } else {
        key.remove(QStringLiteral("ScreenTime"));
    }
    key.sync(); //立即写磁盘
    return key.status() == QSettings::NoError;
#else
    Q_UNUSED(enabled);
    return false;
#endif
}

bool StartupManager::launchedByAutoStart()
{
    if (QCoreApplication::arguments().contains(QStringLiteral("--autostart"))) {//启动参数包含--autostart
        return true;
    }

#ifdef Q_OS_WIN
    if (!isPackaged()) {
        return false;
    }
    return !parentLooksLikeUserLaunch();
#else
    return false;
#endif
}

int StartupManager::runWinRtHelper(const QString &operation)
{
#ifdef Q_OS_WIN
#ifdef SCREENTIME_USE_CPPWINRT
    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);//初始化WinRT运行时环境，设置为多线程模式
        using winrt::Windows::ApplicationModel::StartupTask;        //使用WinRT API中的StartupTask类来管理开机自启动任务
        using winrt::Windows::ApplicationModel::StartupTaskState;   //使用WinRT API中的StartupTaskState枚举来表示开机自启动任务的状态

        const auto task = StartupTask::GetAsync(kStartupTaskId).get();//获取指定ID的开机自启动任务对象
        if (!task) {
            return kHelperError;
        }

        if (operation == QStringLiteral("query")) {
            switch (task.State()) {
            case StartupTaskState::Enabled:
            case StartupTaskState::EnabledByPolicy:
                return kHelperEnabled;
            case StartupTaskState::DisabledByUser: 
                return kHelperDisabledByUser;
            case StartupTaskState::DisabledByPolicy:
                return kHelperDisabledByPolicy;
            default:
                return kHelperDisabled;
            }
        }

        if (operation == QStringLiteral("enable")) {
            const StartupTaskState state = task.State();
            if (state == StartupTaskState::Enabled || state == StartupTaskState::EnabledByPolicy) {
                return kHelperOk;//已经启用
            }
            if (state == StartupTaskState::DisabledByUser ||
                state == StartupTaskState::DisabledByPolicy) {
                return kHelperError;//用户或策略禁用，无法启用
            }
            const StartupTaskState result = task.RequestEnableAsync().get();
            return (result == StartupTaskState::Enabled ||
                    result == StartupTaskState::EnabledByPolicy)
                       ? kHelperOk
                       : kHelperError;
        }

        if (operation == QStringLiteral("disable")) {
            task.Disable();
            return kHelperOk;
        }
    } catch (...) {
        return kHelperError;
    }
#endif
    Q_UNUSED(operation);
    return kHelperError;
#else
    Q_UNUSED(operation);
    return 0;
#endif
}
/*MSIX 安装后进程带有 Package Identity，GetCurrentPackageFullName 能拿到包名；直接运行 exe 则返回
 APPMODEL_ERROR_NO_PACKAGE。所有分支都靠它：

 ┌──────────────────┬──────────────────────┬──────────────────────────────────────────────────────┐
 │ 功能             │ 普通 exe              │ MSIX                                                 │
 ├──────────────────┼──────────────────────┼──────────────────────────────────────────────────────┤
 │ 读自启动状态      │ 读 HKCU\...\Run      │ WinRT StartupTask::GetAsync("ScreenTimeStartupTask") │
 ├──────────────────┼──────────────────────┼──────────────────────────────────────────────────────┤
 │ 开/关自启动       │ 写/删注册表 Run 项    │ WinRT RequestEnableAsync() / Disable()               │
 ├──────────────────┼──────────────────────┼──────────────────────────────────────────────────────┤
 │ 判断是否开机启动   │ 命令行有 --autostart │ 清单 windows.startupTask 无命令行标记，改看父进程       │
 └──────────────────┴──────────────────────┴──────────────────────────────────────────────────────┘*/