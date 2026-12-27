/*
 * alt_cv.c - 极简零界面 Windows 原生键盘钩子：仅将 Left Alt + C / V 映射为复制 / 粘贴
 *            并原生适配 Windows Terminal / CMD / PowerShell（保留物理 Ctrl+C 中断进程）
 *
 * 编译命令:
 *   MSVC (cl): cl /nologo /O1 /W4 /utf-8 alt_cv.c /link /SUBSYSTEM:WINDOWS
 *   MinGW GCC: gcc -Wall -Wextra -Os -s -municode -mwindows alt_cv.c -o alt_cv.exe -luser32 -ladvapi32
 *
 * 命令行参数:
 *   alt_cv.exe                静默启动后台钩子（无窗口、无托盘、0% CPU、~1MB 内存）
 *   alt_cv.exe --stop         优雅卸载钩子并等待后台进程退出
 *   alt_cv.exe --autostart    写入当前路径到开机自启动 (HKCU\...\Run)，并确保后台已运行
 *   alt_cv.exe --no-autostart 仅取消开机自启动（保持当前后台运行）
 *   alt_cv.exe --uninstall    完整卸载清理：停止后台进程、卸载钩子、清除自启动注册表项（之后可直接删文件）
 */

#define _CRT_SECURE_NO_WARNINGS
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "kernel32.lib")
#endif

#define MSG_WND_CLASS L"AltCV_MessageOnly_Window"
#define MUTEX_NAME    L"Local\\AltCV_SingleInstance_Mutex"
#define RUN_REG_PATH  L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define RUN_REG_NAME  L"AltCV"

/* 未分配虚拟键码 0xE8，用于打断 Windows 默认的松开 Alt 激活顶部菜单栏行为 */
#define VK_MENU_MASK  0xE8

typedef enum {
    TARGET_NORMAL = 0,           /* 普通软件: 发送 Ctrl+C / Ctrl+V */
    TARGET_WINDOWS_TERMINAL = 1, /* Windows Terminal: 发送 Ctrl+Shift+C / V（不误发 SIGINT） */
    TARGET_CLASSIC_CONSOLE = 2   /* 传统 CMD / PowerShell (conhost): 发送 Ctrl+Insert / Shift+Insert */
} TargetKind;

static HHOOK g_hook = NULL;
static BOOL  g_swallow_c_up = FALSE;
static BOOL  g_swallow_v_up = FALSE;

/* 仅通过窗口类名识别 Windows Terminal 与 CMD/PowerShell 控制台，零进程句柄开销 */
static TargetKind detect_foreground_target(void) {
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) return TARGET_NORMAL;

    wchar_t cls[64] = {0};
    if (GetClassNameW(hwnd, cls, 63) > 0) {
        if (wcscmp(cls, L"CASCADIA_HOSTING_WINDOW_CLASS") == 0) {
            return TARGET_WINDOWS_TERMINAL;
        }
        if (wcscmp(cls, L"ConsoleWindowClass") == 0) {
            return TARGET_CLASSIC_CONSOLE;
        }
    }
    return TARGET_NORMAL;
}

static void push_key(INPUT *arr, int *count, WORD vk, BOOL key_up) {
    INPUT *in = &arr[(*count)++];
    ZeroMemory(in, sizeof(INPUT));
    in->type = INPUT_KEYBOARD;
    in->ki.wVk = vk;
    in->ki.wScan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    in->ki.dwFlags = key_up ? (DWORD)KEYEVENTF_KEYUP : 0u;
    if (vk == VK_INSERT || vk == VK_RMENU || vk == VK_RCONTROL) {
        in->ki.dwFlags |= (DWORD)KEYEVENTF_EXTENDEDKEY;
    }
}

/* 原子注入复制或粘贴快捷键，屏蔽 Alt 菜单栏闪烁并保持物理 Alt 按住状态 */
static void send_copy_or_paste(BOOL is_copy, TargetKind kind) {
    INPUT inputs[16];
    int n = 0;

    /* 1. 用 0xE8 掩码并临时抬起 Left Alt */
    push_key(inputs, &n, VK_MENU_MASK, FALSE);
    push_key(inputs, &n, VK_MENU_MASK, TRUE);
    push_key(inputs, &n, VK_LMENU, TRUE);

    /* 2. 按目标窗口注入复制/粘贴 */
    if (kind == TARGET_WINDOWS_TERMINAL) {
        WORD key = (WORD)(is_copy ? 'C' : 'V');
        push_key(inputs, &n, VK_LCONTROL, FALSE);
        push_key(inputs, &n, VK_LSHIFT, FALSE);
        push_key(inputs, &n, key, FALSE);
        push_key(inputs, &n, key, TRUE);
        push_key(inputs, &n, VK_LSHIFT, TRUE);
        push_key(inputs, &n, VK_LCONTROL, TRUE);
    } else if (kind == TARGET_CLASSIC_CONSOLE) {
        WORD mod = (WORD)(is_copy ? VK_LCONTROL : VK_LSHIFT);
        push_key(inputs, &n, mod, FALSE);
        push_key(inputs, &n, VK_INSERT, FALSE);
        push_key(inputs, &n, VK_INSERT, TRUE);
        push_key(inputs, &n, mod, TRUE);
    } else {
        WORD key = (WORD)(is_copy ? 'C' : 'V');
        push_key(inputs, &n, VK_LCONTROL, FALSE);
        push_key(inputs, &n, key, FALSE);
        push_key(inputs, &n, key, TRUE);
        push_key(inputs, &n, VK_LCONTROL, TRUE);
    }

    /* 3. 恢复 Left Alt 按下状态（支持按住 Alt 连续 C -> Tab -> V），并用 0xE8 屏蔽后续松开 Alt 的菜单激活 */
    push_key(inputs, &n, VK_LMENU, FALSE);
    push_key(inputs, &n, VK_MENU_MASK, FALSE);
    push_key(inputs, &n, VK_MENU_MASK, TRUE);

    SendInput((UINT)n, inputs, sizeof(INPUT));
}

/* 仅当【只有】Left Alt 按下时才触发（保留 Ctrl+Alt+C、Alt+Shift+C、Win+Alt+C、Right Alt 等） */
static BOOL is_only_left_alt_down(void) {
    if (!(GetAsyncKeyState(VK_LMENU) & 0x8000)) return FALSE;
    if (GetAsyncKeyState(VK_LCONTROL) & 0x8000) return FALSE;
    if (GetAsyncKeyState(VK_RCONTROL) & 0x8000) return FALSE;
    if (GetAsyncKeyState(VK_LSHIFT) & 0x8000)   return FALSE;
    if (GetAsyncKeyState(VK_RSHIFT) & 0x8000)   return FALSE;
    if (GetAsyncKeyState(VK_RMENU) & 0x8000)    return FALSE;
    if (GetAsyncKeyState(VK_LWIN) & 0x8000)     return FALSE;
    if (GetAsyncKeyState(VK_RWIN) & 0x8000)     return FALSE;
    return TRUE;
}

static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        KBDLLHOOKSTRUCT *kbd = (KBDLLHOOKSTRUCT *)lParam;

        if (!(kbd->flags & LLKHF_INJECTED)) {
            BOOL is_down = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);
            BOOL is_up   = (wParam == WM_KEYUP   || wParam == WM_SYSKEYUP);

            if (kbd->vkCode == 'C') {
                if (is_down && is_only_left_alt_down()) {
                    g_swallow_c_up = TRUE;
                    send_copy_or_paste(TRUE, detect_foreground_target());
                    return 1;
                }
                if (is_up && g_swallow_c_up) {
                    g_swallow_c_up = FALSE;
                    return 1;
                }
            } else if (kbd->vkCode == 'V') {
                if (is_down && is_only_left_alt_down()) {
                    g_swallow_v_up = TRUE;
                    send_copy_or_paste(FALSE, detect_foreground_target());
                    return 1;
                }
                if (is_up && g_swallow_v_up) {
                    g_swallow_v_up = FALSE;
                    return 1;
                }
            }
        }
    }
    return CallNextHookEx(g_hook, nCode, wParam, lParam);
}

/* 通知正在运行的后台实例退出，并等待其彻底释放钩子、窗口类、互斥体及文件句柄 */
static BOOL stop_running_instance(DWORD wait_ms) {
    HWND existing = FindWindowExW(HWND_MESSAGE, NULL, MSG_WND_CLASS, NULL);
    if (!existing) return FALSE;

    DWORD pid = 0;
    GetWindowThreadProcessId(existing, &pid);
    HANDLE hProc = NULL;
    if (pid != 0) {
        hProc = OpenProcess(SYNCHRONIZE, FALSE, pid);
    }

    PostMessageW(existing, WM_CLOSE, 0, 0);

    if (hProc) {
        WaitForSingleObject(hProc, wait_ms);
        CloseHandle(hProc);
    }
    return TRUE;
}

/* 从当前用户注册表移除开机自启动项；已不存在时亦视为成功 */
static BOOL remove_autostart_reg(void) {
    HKEY hKey = NULL;
    LONG rc = RegOpenKeyExW(HKEY_CURRENT_USER, RUN_REG_PATH, 0, KEY_SET_VALUE, &hKey);
    if (rc != ERROR_SUCCESS) return FALSE;

    rc = RegDeleteValueW(hKey, RUN_REG_NAME);
    RegCloseKey(hKey);
    return (rc == ERROR_SUCCESS || rc == ERROR_FILE_NOT_FOUND);
}

/* 设置或取消当前用户开机自启动 */
static int set_autostart(BOOL enable) {
    if (!enable) {
        if (!remove_autostart_reg()) {
            MessageBoxW(NULL, L"移除开机自启动注册表项失败。", L"alt-cv", MB_ICONERROR | MB_OK);
            return 1;
        }
        MessageBoxW(NULL, L"已取消开机自启动。", L"alt-cv", MB_ICONINFORMATION | MB_OK);
        return 0;
    }

    HKEY hKey = NULL;
    LONG rc = RegOpenKeyExW(HKEY_CURRENT_USER, RUN_REG_PATH, 0, KEY_SET_VALUE, &hKey);
    if (rc != ERROR_SUCCESS) {
        MessageBoxW(NULL, L"无法打开注册表启动项。", L"alt-cv", MB_ICONERROR | MB_OK);
        return 1;
    }

    wchar_t exe_path[MAX_PATH] = {0};
    wchar_t quoted[MAX_PATH + 4] = {0};
    DWORD len = GetModuleFileNameW(NULL, exe_path, MAX_PATH - 1);
    if (len == 0 || len >= MAX_PATH - 1) {
        RegCloseKey(hKey);
        MessageBoxW(NULL, L"获取当前程序路径失败。", L"alt-cv", MB_ICONERROR | MB_OK);
        return 1;
    }
    wcscpy_s(quoted, MAX_PATH + 4, L"\"");
    wcscat_s(quoted, MAX_PATH + 4, exe_path);
    wcscat_s(quoted, MAX_PATH + 4, L"\"");

    DWORD bytes = (DWORD)((wcslen(quoted) + 1) * sizeof(wchar_t));
    rc = RegSetValueExW(hKey, RUN_REG_NAME, 0, REG_SZ, (const BYTE *)quoted, bytes);
    RegCloseKey(hKey);

    if (rc != ERROR_SUCCESS) {
        MessageBoxW(NULL, L"写入开机自启动注册表项失败。", L"alt-cv", MB_ICONERROR | MB_OK);
        return 1;
    }

    /* 若后台尚未运行，顺便拉起后台实例 */
    if (!FindWindowExW(HWND_MESSAGE, NULL, MSG_WND_CLASS, NULL)) {
        STARTUPINFOW si = {0};
        PROCESS_INFORMATION pi = {0};
        si.cb = sizeof(si);
        if (CreateProcessW(exe_path, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        }
    }

    MessageBoxW(NULL, L"已开启开机自启动，且后台钩子已生效。", L"alt-cv", MB_ICONINFORMATION | MB_OK);
    return 0;
}

/* 完整卸载清理：停止后台钩子进程 + 删除唯一注册表自启项 */
static int uninstall_all(void) {
    stop_running_instance(2000);
    BOOL reg_ok = remove_autostart_reg();
    if (!reg_ok) {
        MessageBoxW(NULL, L"后台进程已停止，但清理注册表启动项时出错。", L"alt-cv 卸载清理", MB_ICONWARNING | MB_OK);
        return 1;
    }
    MessageBoxW(
        NULL,
        L"已完成全部资源清理：\n"
        L"1. 后台键盘钩子已卸载，进程与互斥体已释放\n"
        L"2. 开机自启动注册表项 (HKCU\\...\\Run\\AltCV) 已清除\n\n"
        L"无任何其他系统文件或注册表残留，现在可直接删除本程序目录。",
        L"alt-cv 卸载清理",
        MB_ICONINFORMATION | MB_OK
    );
    return 0;
}

static LRESULT CALLBACK MsgWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CLOSE || msg == WM_DESTROY || (msg == WM_ENDSESSION && wParam != 0)) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmdLine, int nShowCmd) {
    (void)hPrev;
    (void)nShowCmd;

    if (lpCmdLine && lpCmdLine[0] != L'\0') {
        if (wcsstr(lpCmdLine, L"--uninstall")) {
            return uninstall_all();
        }
        if (wcsstr(lpCmdLine, L"--no-autostart")) {
            return set_autostart(FALSE);
        }
        if (wcsstr(lpCmdLine, L"--autostart")) {
            return set_autostart(TRUE);
        }
        if (wcsstr(lpCmdLine, L"--stop") || wcsstr(lpCmdLine, L"-s")) {
            stop_running_instance(2000);
            return 0;
        }
    }

    HANDLE hMutex = CreateMutexW(NULL, TRUE, MUTEX_NAME);
    if (!hMutex || GetLastError() == ERROR_ALREADY_EXISTS) {
        if (hMutex) CloseHandle(hMutex);
        return 0;
    }

    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MsgWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = MSG_WND_CLASS;
    RegisterClassExW(&wc);
    HWND hMsgWnd = CreateWindowExW(0, MSG_WND_CLASS, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, hInst, NULL);

    g_hook = SetWindowsHookExW(WH_KEYBOARD_LL, LowLevelKeyboardProc, hInst, 0);
    if (!g_hook) {
        if (hMsgWnd) DestroyWindow(hMsgWnd);
        UnregisterClassW(MSG_WND_CLASS, hInst);
        ReleaseMutex(hMutex);
        CloseHandle(hMutex);
        return 1;
    }

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    UnhookWindowsHookEx(g_hook);
    g_hook = NULL;
    if (hMsgWnd) DestroyWindow(hMsgWnd);
    UnregisterClassW(MSG_WND_CLASS, hInst);
    ReleaseMutex(hMutex);
    CloseHandle(hMutex);
    return 0;
}
