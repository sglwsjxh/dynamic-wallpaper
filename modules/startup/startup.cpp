#include "startup/startup.h"
#include "logs/log.h"
#include "path/path.h"
#include <windows.h>
#include <string>

namespace {

DWORD RunElevatedSchtasks(const std::wstring& args) {
    SHELLEXECUTEINFOW sei = { sizeof(sei) };
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"runas";
    sei.lpFile = L"schtasks.exe";
    sei.lpParameters = args.c_str();
    sei.nShow = SW_HIDE;
    if (!ShellExecuteExW(&sei)) {
        LOG_ERR << "RunElevatedSchtasks: ShellExecuteExW 失败, err=" << GetLastError();
        return 1;
    }
    WaitForSingleObject(sei.hProcess, INFINITE);
    DWORD exitCode = 1;
    GetExitCodeProcess(sei.hProcess, &exitCode);
    CloseHandle(sei.hProcess);
    return exitCode;
}

// schtasks 命令行无电池参数，默认电池供电不启动，必须走 XML 导入
std::wstring BuildTaskXml(const std::wstring& exePath) {
    return L"<?xml version=\"1.0\" encoding=\"UTF-16\"?>"
           L"<Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\">"
           L"  <Triggers>"
           L"    <LogonTrigger>"
           L"      <Enabled>true</Enabled>"
           L"      <Delay>PT15S</Delay>"
           L"    </LogonTrigger>"
           L"  </Triggers>"
           L"  <Principals>"
           L"    <Principal id=\"Author\">"
           L"      <LogonType>InteractiveToken</LogonType>"
           L"    </Principal>"
           L"  </Principals>"
           L"  <Settings>"
           L"    <MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy>"
           L"    <DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries>"
           L"    <StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>"
           L"    <AllowHardTerminate>true</AllowHardTerminate>"
           L"    <StartWhenAvailable>false</StartWhenAvailable>"
           L"    <RunOnlyIfNetworkAvailable>false</RunOnlyIfNetworkAvailable>"
           L"    <IdleSettings>"
           L"      <StopOnIdleEnd>false</StopOnIdleEnd>"
           L"      <RestartOnIdle>false</RestartOnIdle>"
           L"    </IdleSettings>"
           L"    <Enabled>true</Enabled>"
           L"    <Hidden>false</Hidden>"
           L"    <RunOnlyIfIdle>false</RunOnlyIfIdle>"
           L"    <WakeToRun>false</WakeToRun>"
           L"    <ExecutionTimeLimit>PT0S</ExecutionTimeLimit>"
           L"    <Priority>7</Priority>"
           L"  </Settings>"
           L"  <Actions Context=\"Author\">"
           L"    <Exec>"
           L"      <Command>" + exePath + L"</Command>"
           L"    </Exec>"
           L"  </Actions>"
           L"</Task>";
}

bool WriteXmlFile(const std::wstring& path, const std::wstring& content) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    WORD bom = 0xFEFF;
    WriteFile(h, &bom, sizeof(bom), &written, nullptr);
    WriteFile(h, content.c_str(), (DWORD)(content.size() * sizeof(wchar_t)), &written, nullptr);
    CloseHandle(h);
    return true;
}

}

namespace startup {

void EnsureTask() {
    const std::wstring exePath = path::GetExePath();
    if (exePath.empty()) return;

    wchar_t tempDir[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, tempDir);
    std::wstring xmlPath = std::wstring(tempDir) + L"DynamicWallpaper_task.xml";

    if (!WriteXmlFile(xmlPath, BuildTaskXml(exePath))) {
        LOG_ERR << "开机自启任务 XML 写入失败: " << xmlPath;
        return;
    }

    std::wstring args = L"/Create /TN \"DynamicWallpaper\" /XML \"" + xmlPath + L"\" /F";
    DWORD code = RunElevatedSchtasks(args);
    DeleteFileW(xmlPath.c_str());
    if (code == 0)
        LOG_INFO << "开机自启任务已注册";
    else
        LOG_WARN << "开机自启任务注册失败, exitCode=" << code;
}

void RemoveTask() {
    DWORD code = RunElevatedSchtasks(L"/Delete /TN \"DynamicWallpaper\" /F");
    if (code == 0)
        LOG_INFO << "开机自启任务已移除";
    else
        LOG_WARN << "开机自启任务移除失败, exitCode=" << code;
}

}