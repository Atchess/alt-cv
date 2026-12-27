/*
 * alt_cv.c - Windows Native Left Alt + C/V Copy & Paste Hook
 *            Bilingual (Chinese & English) UI, CLI, Formal Installer, and Windows Settings Uninstaller
 *
 * Build:
 *   MSVC:  rc /nologo alt_cv.rc && cl /nologo /O1 /MT /W4 /WX /utf-8 alt_cv.c alt_cv.res /link /SUBSYSTEM:WINDOWS /MANIFEST:NO
 *   MinGW: windres alt_cv.rc -O coff -o alt_cv.res.o && gcc -Wall -Wextra -Os -s -municode -mwindows alt_cv.c alt_cv.res.o -o alt_cv.exe -luser32 -lgdi32 -ladvapi32 -lshell32 -lole32 -luuid
 */

#define _CRT_SECURE_NO_WARNINGS
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <shellapi.h>
#include <objbase.h>
#include <shlobj.h>
#include <wchar.h>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "kernel32.lib")
#endif

#define APP_VERSION       L"1.2.3"
#define APP_DISPLAY_NAME  L"Alt+C/V Copy & Paste"
#define APP_PUBLISHER     L"Atchess"
#define APP_ABOUT_URL     L"https://github.com/Atchess/alt-cv"

#define IDI_APP_ICON      1
#define MSG_WND_CLASS     L"AltCV_MessageOnly_Window"
#define UI_WND_CLASS      L"AltCV_ControlPanel_Window"
#define MUTEX_NAME        L"Local\\AltCV_SingleInstance_Mutex"

#define RUN_REG_PATH      L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define RUN_REG_NAME      L"AltCV"
#define UNINST_REG_PATH   L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\AltCV"

/* UI Control IDs */
#define IDC_LBL_TITLE     101
#define IDC_LBL_SUBTITLE  102
#define IDC_GRP_STATUS    103
#define IDC_LBL_INST      104
#define IDC_LBL_HOOK      105
#define IDC_LBL_AUTO      106
#define IDC_BTN_INSTALL   201
#define IDC_BTN_TOGGLE    202
#define IDC_BTN_AUTO      203
#define IDC_BTN_OPENDIR   204
#define IDC_BTN_UNINSTALL 205
#define IDC_BTN_LANG      206
#define IDT_STATUS_TIMER  301

/* ======================== Bilingual String Table ======================== */

typedef struct {
    const wchar_t *lang_switch_btn;
    const wchar_t *subtitle;
    const wchar_t *grp_status;
    const wchar_t *inst_yes_prefix;
    const wchar_t *inst_yes_simple;
    const wchar_t *inst_no;
    const wchar_t *hook_running;
    const wchar_t *hook_stopped;
    const wchar_t *auto_on;
    const wchar_t *auto_off;
    const wchar_t *btn_install_new;
    const wchar_t *btn_install_upd;
    const wchar_t *btn_stop_hook;
    const wchar_t *btn_start_hook;
    const wchar_t *btn_disable_auto;
    const wchar_t *btn_enable_auto;
    const wchar_t *btn_open_dir;
    const wchar_t *btn_uninstall;
    const wchar_t *lnk_desc;
    const wchar_t *err_resolve_dir;
    const wchar_t *err_copy_exe;
    const wchar_t *msg_inst_done_p1;
    const wchar_t *msg_inst_done_p2;
    const wchar_t *ask_uninst_title;
    const wchar_t *ask_uninst_body;
    const wchar_t *msg_uninst_title;
    const wchar_t *msg_uninst_done;
    const wchar_t *msg_auto_on_ok;
    const wchar_t *msg_auto_on_err;
    const wchar_t *msg_auto_off_ok;
    const wchar_t *msg_auto_off_err;
    const wchar_t *help_title;
    const wchar_t *help_body;
} UiStrings;

static const UiStrings STR_ZH = {
    L"English",
    L"将 Left Alt + C/V 映射为复制粘贴（保留 Alt+Tab 与终端 Ctrl+C）",
    L"当前系统状态",
    L"安装状态：已安装 (",
    L"安装状态：已安装",
    L"安装状态：未正式安装（建议点击下方一键安装到固定目录）",
    L"后台钩子：● 运行中（Left Alt + C/V 已生效）",
    L"后台钩子：○ 已停止",
    L"开机自启：已开启",
    L"开机自启：未开启",
    L"一键安装并启用（注册到开始菜单与 Windows 设置）",
    L"重新安装 / 更新到系统安装目录",
    L"停止后台钩子",
    L"启动后台钩子",
    L"关闭开机自启",
    L"开启开机自启",
    L"打开安装目录",
    L"彻底卸载...",
    L"Alt+C/V 复制粘贴管理与设置",
    L"解析系统安装目录失败。",
    L"复制程序文件到安装目录失败。",
    L"安装完成并已启用！\n\n• 安装目录：\n  ",
    L"\n• 已开启开机自启动，后台钩子已生效\n• 可随时在「开始菜单」搜 Alt+C/V 打开本面板\n• 可直接在「Windows 设置 → 应用 → 已安装的应用」中修改或卸载",
    L"卸载 Alt+C/V Copy & Paste",
    L"确定要彻底卸载 Alt+C/V Copy & Paste 吗？\n\n"
    L"将执行以下清理：\n"
    L"• 停止后台键盘钩子进程\n"
    L"• 清除开机自启动注册表项\n"
    L"• 移除开始菜单快捷方式与 Windows「已安装的应用」列表项\n"
    L"• 删除安装目录 (%LOCALAPPDATA%\\Programs\\AltCV)",
    L"卸载完成",
    L"已完成全部资源清理与卸载！\n\n所有注册表项、快捷方式及安装目录均已清除，无任何系统残留。",
    L"已开启开机自启动，且后台钩子已生效。",
    L"写入开机自启动注册表项失败。",
    L"已取消开机自启动。",
    L"移除开机自启动注册表项失败。",
    APP_DISPLAY_NAME L" - 命令行帮助",
    L"Alt+C/V Copy & Paste (v" APP_VERSION L") 用法说明：\n\n"
    L"  alt_cv.exe                  打开图形管理面板 (UI)\n"
    L"  alt_cv.exe --ui             打开图形管理面板 (UI)\n"
    L"  alt_cv.exe --install        正式安装到用户程序目录、创建开始菜单与 Windows 设置卸载项，并启动后台钩子\n"
    L"  alt_cv.exe --uninstall      彻底卸载（停止后台钩子、清除注册表与快捷方式、删除安装目录）\n"
    L"  alt_cv.exe --daemon         静默启动后台键盘钩子（0 窗口、0 托盘、~1MB 内存）\n"
    L"  alt_cv.exe --stop           停止正在运行的后台键盘钩子\n"
    L"  alt_cv.exe --autostart      开启开机自启动\n"
    L"  alt_cv.exe --no-autostart   关闭开机自启动\n"
    L"  alt_cv.exe --lang zh|en     指定界面/提示语言（默认英文 Default: English）\n"
    L"  (安装/卸载/自启命令均可附加 --quiet 执行无弹窗静默操作)"
};

static const UiStrings STR_EN = {
    L"中文",
    L"Remap Left Alt + C/V to Copy/Paste (keeps Alt+Tab & Terminal Ctrl+C)",
    L"Current System Status",
    L"Install: Installed (",
    L"Install: Installed",
    L"Install: Not installed (portable mode - click below to install)",
    L"Hook: ● Running (Left Alt + C/V active)",
    L"Hook: ○ Stopped",
    L"Autostart: Enabled",
    L"Autostart: Disabled",
    L"Install & Enable (Start Menu + Windows Settings)",
    L"Reinstall / Update Installed Binary",
    L"Stop Background Hook",
    L"Start Background Hook",
    L"Disable Autostart",
    L"Enable Autostart",
    L"Open Install Folder",
    L"Uninstall...",
    L"Alt+C/V Copy & Paste Manager",
    L"Failed to resolve user installation directory.",
    L"Failed to copy executable to installation directory.",
    L"Installation complete and active!\n\n• Install location:\n  ",
    L"\n• Login autostart enabled & background hook running\n• Search 'Alt+C/V' in Start Menu anytime to open this panel\n• Modify or uninstall anytime via Windows Settings -> Apps -> Installed apps",
    L"Uninstall Alt+C/V Copy & Paste",
    L"Are you sure you want to completely uninstall Alt+C/V Copy & Paste?\n\n"
    L"This will:\n"
    L"• Stop the background keyboard hook process\n"
    L"• Remove the login autostart registry entry\n"
    L"• Remove Start Menu shortcut & Windows Installed Apps entry\n"
    L"• Delete installation folder (%LOCALAPPDATA%\\Programs\\AltCV)",
    L"Uninstall Complete",
    L"All resources have been cleaned up and uninstalled!\n\nRegistry entries, shortcuts, and the installation directory have been removed with zero residue.",
    L"Login autostart enabled and background hook is running.",
    L"Failed to write login autostart registry entry.",
    L"Login autostart disabled.",
    L"Failed to remove login autostart registry entry.",
    APP_DISPLAY_NAME L" - CLI Help",
    L"Alt+C/V Copy & Paste (v" APP_VERSION L") Usage:\n\n"
    L"  alt_cv.exe                  Open graphical control panel (UI)\n"
    L"  alt_cv.exe --ui             Open graphical control panel (UI)\n"
    L"  alt_cv.exe --install        Install to %LOCALAPPDATA%\\Programs\\AltCV, register Start Menu & Windows Settings, and start hook\n"
    L"  alt_cv.exe --uninstall      Completely uninstall (stop hook, clean registry & shortcuts, delete install folder)\n"
    L"  alt_cv.exe --daemon         Run background hook silently (0 windows, 0 tray icon, ~1MB RAM)\n"
    L"  alt_cv.exe --stop           Stop the running background hook\n"
    L"  alt_cv.exe --autostart      Enable login autostart\n"
    L"  alt_cv.exe --no-autostart   Disable login autostart\n"
    L"  alt_cv.exe --lang zh|en     Set UI/message language (default: English)\n"
    L"  (Add --quiet to install/uninstall/autostart for silent non-interactive execution)"
};

static BOOL g_is_zh = FALSE;

static const UiStrings *T(void) {
    return g_is_zh ? &STR_ZH : &STR_EN;
}

static void init_language(LPCWSTR cmd) {
    /* Default to English; switch to Chinese only when explicitly requested via CLI or UI button */
    g_is_zh = FALSE;
    if (cmd && cmd[0] != L'\0') {
        if (wcsstr(cmd, L"--lang=zh") || wcsstr(cmd, L"--lang zh") || wcsstr(cmd, L"--zh")) {
            g_is_zh = TRUE;
        } else if (wcsstr(cmd, L"--lang=en") || wcsstr(cmd, L"--lang en") || wcsstr(cmd, L"--en")) {
            g_is_zh = FALSE;
        }
    }
}

/* ======================== 1. Core Keyboard Hook ======================== */

typedef enum {
    TARGET_NORMAL = 0,
    TARGET_TERMINAL = 1 /* Windows Terminal & Classic CMD/PowerShell conhost */
} TargetKind;

static HHOOK g_hook = NULL;
static BOOL  g_swallow_c_up = FALSE;
static BOOL  g_swallow_v_up = FALSE;

/* UI Control Handles */
static HFONT g_font_title = NULL;
static HFONT g_font_bold  = NULL;
static HFONT g_font_norm  = NULL;
static HWND  g_lbl_sub    = NULL;
static HWND  g_grp_status = NULL;
static HWND  g_lbl_inst   = NULL;
static HWND  g_lbl_hook   = NULL;
static HWND  g_lbl_auto   = NULL;
static HWND  g_btn_inst   = NULL;
static HWND  g_btn_toggle = NULL;
static HWND  g_btn_auto   = NULL;
static HWND  g_btn_dir    = NULL;
static HWND  g_btn_uninst = NULL;
static HWND  g_btn_lang   = NULL;
static BOOL  g_relaunch_installed_ui = FALSE;

static TargetKind detect_foreground_target(void) {
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) return TARGET_NORMAL;

    HWND root = GetAncestor(hwnd, GA_ROOT);
    if (root) hwnd = root;

    wchar_t cls[64] = {0};
    if (GetClassNameW(hwnd, cls, 63) > 0) {
        if (wcscmp(cls, L"CASCADIA_HOSTING_WINDOW_CLASS") == 0 ||
            wcscmp(cls, L"ConsoleWindowClass") == 0) {
            return TARGET_TERMINAL;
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

static void send_copy_or_paste(BOOL is_copy, TargetKind kind) {
    INPUT inputs[10];
    int n = 0;

    /*
     * Use pure modifier overlap (press target modifier Ctrl/Shift BEFORE releasing Left Alt,
     * and restore Left Alt BEFORE releasing target modifier) instead of dummy VK 0xE8:
     * 1. Prevents Windows DefWindowProc from activating the app menu bar on Alt release.
     * 2. Never injects a non-modifier key (like 0xE8), which would prematurely clear
     *    highlighted text selection in Windows Terminal before Copy executes!
     */
    if (kind == TARGET_TERMINAL) {
        /* Copy: Ctrl + Insert | Paste: Shift + Insert
         * Works natively in Windows Terminal (terminal pane + search/command palette inputs)
         * and classic conhost (CMD/PowerShell), never sends SIGINT, and avoids global Ctrl+Shift+C conflicts. */
        WORD mod = (WORD)(is_copy ? VK_LCONTROL : VK_LSHIFT);
        push_key(inputs, &n, mod, FALSE);
        push_key(inputs, &n, VK_LMENU, TRUE);

        push_key(inputs, &n, VK_INSERT, FALSE);
        push_key(inputs, &n, VK_INSERT, TRUE);

        push_key(inputs, &n, VK_LMENU, FALSE);
        push_key(inputs, &n, mod, TRUE);
    } else {
        WORD key = (WORD)(is_copy ? 'C' : 'V');
        push_key(inputs, &n, VK_LCONTROL, FALSE);
        push_key(inputs, &n, VK_LMENU, TRUE);

        push_key(inputs, &n, key, FALSE);
        push_key(inputs, &n, key, TRUE);

        push_key(inputs, &n, VK_LMENU, FALSE);
        push_key(inputs, &n, VK_LCONTROL, TRUE);
    }

    SendInput((UINT)n, inputs, sizeof(INPUT));
}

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

static LRESULT CALLBACK MsgWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CLOSE || msg == WM_DESTROY || (msg == WM_ENDSESSION && wParam != 0)) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static int run_daemon(HINSTANCE hInst) {
    /* Switch CWD to System32 so the long-running daemon never holds a directory lock on any user/download folder */
    wchar_t sys_dir[MAX_PATH] = {0};
    if (GetSystemDirectoryW(sys_dir, MAX_PATH) > 0) {
        SetCurrentDirectoryW(sys_dir);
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

/* ======================== 2. Install, Autostart & Uninstall ======================== */

static BOOL get_install_paths(wchar_t *dir_out, size_t dir_cch, wchar_t *exe_out, size_t exe_cch) {
    DWORD n = ExpandEnvironmentStringsW(L"%LOCALAPPDATA%\\Programs\\AltCV", dir_out, (DWORD)dir_cch);
    if (n == 0 || n >= dir_cch) return FALSE;
    if (exe_out && exe_cch > 0) {
        wcscpy_s(exe_out, exe_cch, dir_out);
        wcscat_s(exe_out, exe_cch, L"\\alt_cv.exe");
    }
    return TRUE;
}

static BOOL get_startmenu_lnk_path(wchar_t *lnk_out, size_t lnk_cch) {
    DWORD n = ExpandEnvironmentStringsW(
        L"%APPDATA%\\Microsoft\\Windows\\Start Menu\\Programs\\Alt+C-V Copy & Paste.lnk",
        lnk_out,
        (DWORD)lnk_cch
    );
    return (n > 0 && n < lnk_cch);
}

static BOOL is_installed(void) {
    wchar_t dir[MAX_PATH] = {0};
    wchar_t exe[MAX_PATH] = {0};
    if (!get_install_paths(dir, MAX_PATH, exe, MAX_PATH)) return FALSE;
    DWORD attr = GetFileAttributesW(exe);
    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY));
}

static BOOL is_daemon_running(void) {
    return FindWindowExW(HWND_MESSAGE, NULL, MSG_WND_CLASS, NULL) != NULL;
}

static BOOL is_autostart_enabled(void) {
    HKEY hKey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_REG_PATH, 0, KEY_QUERY_VALUE, &hKey) != ERROR_SUCCESS) {
        return FALSE;
    }
    DWORD type = 0;
    DWORD size = 0;
    LONG rc = RegQueryValueExW(hKey, RUN_REG_NAME, NULL, &type, NULL, &size);
    RegCloseKey(hKey);
    return (rc == ERROR_SUCCESS && size > 2);
}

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

static BOOL get_preferred_exe_path(wchar_t *out_exe, size_t cch) {
    wchar_t dir[MAX_PATH] = {0};
    wchar_t inst_exe[MAX_PATH] = {0};
    if (get_install_paths(dir, MAX_PATH, inst_exe, MAX_PATH)) {
        DWORD attr = GetFileAttributesW(inst_exe);
        if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY)) {
            wcscpy_s(out_exe, cch, inst_exe);
            return TRUE;
        }
    }
    DWORD len = GetModuleFileNameW(NULL, out_exe, (DWORD)(cch - 1));
    return (len > 0 && len < cch - 1);
}

static BOOL start_daemon_process(const wchar_t *target_exe) {
    if (is_daemon_running()) return TRUE;

    wchar_t exe_buf[MAX_PATH] = {0};
    if (!target_exe || target_exe[0] == L'\0') {
        if (!get_preferred_exe_path(exe_buf, MAX_PATH)) return FALSE;
        target_exe = exe_buf;
    }

    wchar_t cmd[MAX_PATH + 32] = {0};
    wcscpy_s(cmd, MAX_PATH + 32, L"\"");
    wcscat_s(cmd, MAX_PATH + 32, target_exe);
    wcscat_s(cmd, MAX_PATH + 32, L"\" --daemon");

    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi = {0};
    si.cb = sizeof(si);
    wchar_t sys_dir[MAX_PATH] = {0};
    LPCWSTR cwd = (GetSystemDirectoryW(sys_dir, MAX_PATH) > 0) ? sys_dir : NULL;
    if (!CreateProcessW(target_exe, cmd, NULL, NULL, FALSE, 0, NULL, cwd, &si, &pi)) {
        return FALSE;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    for (int i = 0; i < 10; ++i) {
        if (is_daemon_running()) break;
        Sleep(50);
    }
    return TRUE;
}

static BOOL write_reg_sz(HKEY hKey, const wchar_t *name, const wchar_t *val) {
    DWORD bytes = (DWORD)((wcslen(val) + 1u) * sizeof(wchar_t));
    return RegSetValueExW(hKey, name, 0, REG_SZ, (const BYTE *)val, bytes) == ERROR_SUCCESS;
}

static BOOL write_reg_dword(HKEY hKey, const wchar_t *name, DWORD val) {
    return RegSetValueExW(hKey, name, 0, REG_DWORD, (const BYTE *)&val, sizeof(DWORD)) == ERROR_SUCCESS;
}

static BOOL set_autostart_for_exe(const wchar_t *exe_path, BOOL enable) {
    HKEY hKey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_REG_PATH, 0, KEY_SET_VALUE, &hKey) != ERROR_SUCCESS) {
        return FALSE;
    }
    BOOL ok = FALSE;
    if (enable) {
        wchar_t target[MAX_PATH] = {0};
        if (!exe_path || exe_path[0] == L'\0') {
            if (!get_preferred_exe_path(target, MAX_PATH)) {
                RegCloseKey(hKey);
                return FALSE;
            }
            exe_path = target;
        }
        wchar_t cmd[MAX_PATH + 32] = {0};
        wcscpy_s(cmd, MAX_PATH + 32, L"\"");
        wcscat_s(cmd, MAX_PATH + 32, exe_path);
        wcscat_s(cmd, MAX_PATH + 32, L"\" --daemon");
        ok = write_reg_sz(hKey, RUN_REG_NAME, cmd);
    } else {
        LONG rc = RegDeleteValueW(hKey, RUN_REG_NAME);
        ok = (rc == ERROR_SUCCESS || rc == ERROR_FILE_NOT_FOUND);
    }
    RegCloseKey(hKey);
    return ok;
}

static BOOL create_startmenu_shortcut(const wchar_t *installed_exe, const wchar_t *install_dir) {
    wchar_t lnk_path[MAX_PATH] = {0};
    if (!get_startmenu_lnk_path(lnk_path, MAX_PATH)) return FALSE;

    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    BOOL need_uninit = SUCCEEDED(hr);

    IShellLinkW *psl = NULL;
    BOOL ok = FALSE;
    if (SUCCEEDED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&psl))) {
        psl->lpVtbl->SetPath(psl, installed_exe);
        psl->lpVtbl->SetArguments(psl, L"--ui");
        psl->lpVtbl->SetWorkingDirectory(psl, install_dir);
        psl->lpVtbl->SetDescription(psl, T()->lnk_desc);
        psl->lpVtbl->SetIconLocation(psl, installed_exe, 0);

        IPersistFile *ppf = NULL;
        if (SUCCEEDED(psl->lpVtbl->QueryInterface(psl, &IID_IPersistFile, (void **)&ppf))) {
            if (SUCCEEDED(ppf->lpVtbl->Save(ppf, lnk_path, TRUE))) {
                ok = TRUE;
            }
            ppf->lpVtbl->Release(ppf);
        }
        psl->lpVtbl->Release(psl);
    }

    if (need_uninit) CoUninitialize();
    return ok;
}

static BOOL register_windows_uninstall_entry(const wchar_t *install_dir, const wchar_t *installed_exe) {
    HKEY hKey = NULL;
    DWORD disp = 0;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, UNINST_REG_PATH, 0, NULL, 0, KEY_SET_VALUE, NULL, &hKey, &disp) != ERROR_SUCCESS) {
        return FALSE;
    }

    wchar_t icon_str[MAX_PATH + 16] = {0};
    wcscpy_s(icon_str, MAX_PATH + 16, installed_exe);
    wcscat_s(icon_str, MAX_PATH + 16, L",0");

    wchar_t uninst_cmd[MAX_PATH + 32] = {0};
    wcscpy_s(uninst_cmd, MAX_PATH + 32, L"\"");
    wcscat_s(uninst_cmd, MAX_PATH + 32, installed_exe);
    wcscat_s(uninst_cmd, MAX_PATH + 32, L"\" --uninstall");

    wchar_t quiet_cmd[MAX_PATH + 48] = {0};
    wcscpy_s(quiet_cmd, MAX_PATH + 48, L"\"");
    wcscat_s(quiet_cmd, MAX_PATH + 48, installed_exe);
    wcscat_s(quiet_cmd, MAX_PATH + 48, L"\" --uninstall --quiet");

    wchar_t modify_cmd[MAX_PATH + 32] = {0};
    wcscpy_s(modify_cmd, MAX_PATH + 32, L"\"");
    wcscat_s(modify_cmd, MAX_PATH + 32, installed_exe);
    wcscat_s(modify_cmd, MAX_PATH + 32, L"\" --ui");

    write_reg_sz(hKey, L"DisplayName", APP_DISPLAY_NAME);
    write_reg_sz(hKey, L"DisplayVersion", APP_VERSION);
    write_reg_sz(hKey, L"Publisher", APP_PUBLISHER);
    write_reg_sz(hKey, L"DisplayIcon", icon_str);
    write_reg_sz(hKey, L"InstallLocation", install_dir);
    write_reg_sz(hKey, L"UninstallString", uninst_cmd);
    write_reg_sz(hKey, L"QuietUninstallString", quiet_cmd);
    write_reg_sz(hKey, L"ModifyPath", modify_cmd);
    write_reg_sz(hKey, L"URLInfoAbout", APP_ABOUT_URL);
    write_reg_dword(hKey, L"NoModify", 0u);
    write_reg_dword(hKey, L"NoRepair", 1u);
    write_reg_dword(hKey, L"EstimatedSize", 148u);

    RegCloseKey(hKey);
    return TRUE;
}

static int perform_install(HWND hwnd_parent, BOOL quiet) {
    wchar_t cur_exe[MAX_PATH] = {0};
    wchar_t inst_dir[MAX_PATH] = {0};
    wchar_t inst_exe[MAX_PATH] = {0};
    wchar_t programs_dir[MAX_PATH] = {0};

    if (GetModuleFileNameW(NULL, cur_exe, MAX_PATH - 1) == 0 ||
        !get_install_paths(inst_dir, MAX_PATH, inst_exe, MAX_PATH)) {
        if (!quiet) MessageBoxW(hwnd_parent, T()->err_resolve_dir, APP_DISPLAY_NAME, MB_ICONERROR | MB_OK);
        return 1;
    }

    stop_running_instance(3000);

    if (ExpandEnvironmentStringsW(L"%LOCALAPPDATA%\\Programs", programs_dir, MAX_PATH) > 0) {
        CreateDirectoryW(programs_dir, NULL);
    }
    CreateDirectoryW(inst_dir, NULL);

    if (_wcsicmp(cur_exe, inst_exe) != 0) {
        if (!CopyFileW(cur_exe, inst_exe, FALSE)) {
            if (!quiet) MessageBoxW(hwnd_parent, T()->err_copy_exe, APP_DISPLAY_NAME, MB_ICONERROR | MB_OK);
            return 1;
        }
    }

    register_windows_uninstall_entry(inst_dir, inst_exe);
    create_startmenu_shortcut(inst_exe, inst_dir);
    set_autostart_for_exe(inst_exe, TRUE);
    start_daemon_process(inst_exe);

    if (!quiet) {
        wchar_t msg[640] = {0};
        wcscpy_s(msg, 640, T()->msg_inst_done_p1);
        wcscat_s(msg, 640, inst_dir);
        wcscat_s(msg, 640, T()->msg_inst_done_p2);
        MessageBoxW(hwnd_parent, msg, APP_DISPLAY_NAME, MB_ICONINFORMATION | MB_OK);
    }
    return 0;
}

static void schedule_self_delete(const wchar_t *inst_exe, const wchar_t *inst_dir) {
    wchar_t temp_dir[MAX_PATH] = {0};
    if (GetTempPathW(MAX_PATH, temp_dir) == 0) return;

    wchar_t cmd[MAX_PATH * 3] = {0};
    wcscpy_s(cmd, MAX_PATH * 3, L"cmd.exe /c \"for /L %i in (1,1,25) do (del /f /q \"");
    wcscat_s(cmd, MAX_PATH * 3, inst_exe);
    wcscat_s(cmd, MAX_PATH * 3, L"\" >nul 2>nul && rmdir \"");
    wcscat_s(cmd, MAX_PATH * 3, inst_dir);
    wcscat_s(cmd, MAX_PATH * 3, L"\" >nul 2>nul && exit /b 0 || ping 127.0.0.1 -n 2 >nul)\"");

    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi = {0};
    si.cb = sizeof(si);
    if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, temp_dir, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
}

static int perform_uninstall(HWND hwnd_parent, BOOL quiet, BOOL *out_self_deleting) {
    if (out_self_deleting) *out_self_deleting = FALSE;

    if (!quiet) {
        int ans = MessageBoxW(
            hwnd_parent,
            T()->ask_uninst_body,
            T()->ask_uninst_title,
            MB_ICONQUESTION | MB_YESNO | MB_DEFBUTTON2
        );
        if (ans != IDYES) return -1;
    }

    stop_running_instance(3000);
    set_autostart_for_exe(NULL, FALSE);
    RegDeleteKeyW(HKEY_CURRENT_USER, UNINST_REG_PATH);

    wchar_t lnk_path[MAX_PATH] = {0};
    if (get_startmenu_lnk_path(lnk_path, MAX_PATH)) {
        DeleteFileW(lnk_path);
    }

    wchar_t cur_exe[MAX_PATH] = {0};
    wchar_t inst_dir[MAX_PATH] = {0};
    wchar_t inst_exe[MAX_PATH] = {0};
    GetModuleFileNameW(NULL, cur_exe, MAX_PATH - 1);

    BOOL need_self_del = FALSE;
    if (get_install_paths(inst_dir, MAX_PATH, inst_exe, MAX_PATH)) {
        if (_wcsicmp(cur_exe, inst_exe) == 0) {
            need_self_del = TRUE;
        } else {
            DeleteFileW(inst_exe);
            RemoveDirectoryW(inst_dir);
        }
    }

    if (!quiet) {
        MessageBoxW(hwnd_parent, T()->msg_uninst_done, T()->msg_uninst_title, MB_ICONINFORMATION | MB_OK);
    }

    if (need_self_del) {
        if (out_self_deleting) *out_self_deleting = TRUE;
        schedule_self_delete(inst_exe, inst_dir);
    }
    return 0;
}

/* ======================== 3. Native Bilingual Win32 UI ======================== */

static int get_window_dpi(HWND hwnd) {
    typedef UINT (WINAPI *GetDpiForWindow_t)(HWND);
    HMODULE hUser = GetModuleHandleW(L"user32.dll");
    if (hUser) {
        GetDpiForWindow_t fn = (GetDpiForWindow_t)(void *)GetProcAddress(hUser, "GetDpiForWindow");
        if (fn && hwnd) {
            UINT d = fn(hwnd);
            if (d >= 96u) return (int)d;
        }
    }
    HDC hdc = GetDC(hwnd);
    int dpi = 96;
    if (hdc) {
        dpi = GetDeviceCaps(hdc, LOGPIXELSX);
        ReleaseDC(hwnd, hdc);
    }
    return (dpi >= 96) ? dpi : 96;
}

static int scale_px(int px, int dpi) {
    return MulDiv(px, dpi, 96);
}

static void refresh_ui_status(void) {
    const UiStrings *s = T();
    BOOL inst = is_installed();
    BOOL running = is_daemon_running();
    BOOL autostart = is_autostart_enabled();

    SetWindowTextW(g_btn_lang, s->lang_switch_btn);
    SetWindowTextW(g_lbl_sub, s->subtitle);
    SetWindowTextW(g_grp_status, s->grp_status);
    SetWindowTextW(g_btn_dir, s->btn_open_dir);
    SetWindowTextW(g_btn_uninst, s->btn_uninstall);

    if (inst) {
        wchar_t dir[MAX_PATH] = {0};
        wchar_t txt[MAX_PATH + 64] = {0};
        if (get_install_paths(dir, MAX_PATH, NULL, 0)) {
            wcscpy_s(txt, MAX_PATH + 64, s->inst_yes_prefix);
            wcscat_s(txt, MAX_PATH + 64, dir);
            wcscat_s(txt, MAX_PATH + 64, L")");
        } else {
            wcscpy_s(txt, MAX_PATH + 64, s->inst_yes_simple);
        }
        SetWindowTextW(g_lbl_inst, txt);
        SetWindowTextW(g_btn_inst, s->btn_install_upd);
        EnableWindow(g_btn_dir, TRUE);
    } else {
        SetWindowTextW(g_lbl_inst, s->inst_no);
        SetWindowTextW(g_btn_inst, s->btn_install_new);
        EnableWindow(g_btn_dir, FALSE);
    }

    if (running) {
        SetWindowTextW(g_lbl_hook, s->hook_running);
        SetWindowTextW(g_btn_toggle, s->btn_stop_hook);
    } else {
        SetWindowTextW(g_lbl_hook, s->hook_stopped);
        SetWindowTextW(g_btn_toggle, s->btn_start_hook);
    }

    if (autostart) {
        SetWindowTextW(g_lbl_auto, s->auto_on);
        SetWindowTextW(g_btn_auto, s->btn_disable_auto);
    } else {
        SetWindowTextW(g_lbl_auto, s->auto_off);
        SetWindowTextW(g_btn_auto, s->btn_enable_auto);
    }
}

static LRESULT CALLBACK UiWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        HINSTANCE hInst = ((LPCREATESTRUCTW)lParam)->hInstance;
        int dpi = get_window_dpi(hwnd);

        g_font_title = CreateFontW(-MulDiv(12, dpi, 72), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
        g_font_bold  = CreateFontW(-MulDiv(9, dpi, 72), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
        g_font_norm  = CreateFontW(-MulDiv(9, dpi, 72), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");

        HWND hIconCtrl = CreateWindowExW(0, L"STATIC", NULL, WS_CHILD | WS_VISIBLE | SS_ICON | SS_REALSIZECONTROL,
            scale_px(20, dpi), scale_px(16, dpi), scale_px(36, dpi), scale_px(36, dpi),
            hwnd, NULL, hInst, NULL);
        HICON hBigIcon = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON,
                                           scale_px(36, dpi), scale_px(36, dpi), LR_DEFAULTCOLOR);
        if (hBigIcon) SendMessageW(hIconCtrl, STM_SETICON, (WPARAM)hBigIcon, 0);

        HWND hTitle = CreateWindowExW(0, L"STATIC", L"Alt+C/V Copy & Paste  v" APP_VERSION,
            WS_CHILD | WS_VISIBLE,
            scale_px(68, dpi), scale_px(14, dpi), scale_px(296, dpi), scale_px(24, dpi),
            hwnd, (HMENU)(INT_PTR)IDC_LBL_TITLE, hInst, NULL);
        SendMessageW(hTitle, WM_SETFONT, (WPARAM)g_font_title, TRUE);

        g_btn_lang = CreateWindowExW(0, L"BUTTON", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            scale_px(372, dpi), scale_px(13, dpi), scale_px(70, dpi), scale_px(26, dpi),
            hwnd, (HMENU)(INT_PTR)IDC_BTN_LANG, hInst, NULL);
        SendMessageW(g_btn_lang, WM_SETFONT, (WPARAM)g_font_norm, TRUE);

        g_lbl_sub = CreateWindowExW(0, L"STATIC", L"",
            WS_CHILD | WS_VISIBLE,
            scale_px(68, dpi), scale_px(40, dpi), scale_px(374, dpi), scale_px(20, dpi),
            hwnd, (HMENU)(INT_PTR)IDC_LBL_SUBTITLE, hInst, NULL);
        SendMessageW(g_lbl_sub, WM_SETFONT, (WPARAM)g_font_norm, TRUE);

        g_grp_status = CreateWindowExW(0, L"BUTTON", L"",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            scale_px(18, dpi), scale_px(68, dpi), scale_px(424, dpi), scale_px(104, dpi),
            hwnd, (HMENU)(INT_PTR)IDC_GRP_STATUS, hInst, NULL);
        SendMessageW(g_grp_status, WM_SETFONT, (WPARAM)g_font_bold, TRUE);

        g_lbl_inst = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_PATHELLIPSIS,
            scale_px(32, dpi), scale_px(92, dpi), scale_px(396, dpi), scale_px(20, dpi),
            hwnd, (HMENU)(INT_PTR)IDC_LBL_INST, hInst, NULL);
        SendMessageW(g_lbl_inst, WM_SETFONT, (WPARAM)g_font_norm, TRUE);

        g_lbl_hook = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
            scale_px(32, dpi), scale_px(117, dpi), scale_px(396, dpi), scale_px(20, dpi),
            hwnd, (HMENU)(INT_PTR)IDC_LBL_HOOK, hInst, NULL);
        SendMessageW(g_lbl_hook, WM_SETFONT, (WPARAM)g_font_norm, TRUE);

        g_lbl_auto = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
            scale_px(32, dpi), scale_px(142, dpi), scale_px(396, dpi), scale_px(20, dpi),
            hwnd, (HMENU)(INT_PTR)IDC_LBL_AUTO, hInst, NULL);
        SendMessageW(g_lbl_auto, WM_SETFONT, (WPARAM)g_font_norm, TRUE);

        g_btn_inst = CreateWindowExW(0, L"BUTTON", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
            scale_px(18, dpi), scale_px(186, dpi), scale_px(424, dpi), scale_px(38, dpi),
            hwnd, (HMENU)(INT_PTR)IDC_BTN_INSTALL, hInst, NULL);
        SendMessageW(g_btn_inst, WM_SETFONT, (WPARAM)g_font_bold, TRUE);

        g_btn_toggle = CreateWindowExW(0, L"BUTTON", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            scale_px(18, dpi), scale_px(234, dpi), scale_px(206, dpi), scale_px(34, dpi),
            hwnd, (HMENU)(INT_PTR)IDC_BTN_TOGGLE, hInst, NULL);
        SendMessageW(g_btn_toggle, WM_SETFONT, (WPARAM)g_font_norm, TRUE);

        g_btn_auto = CreateWindowExW(0, L"BUTTON", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            scale_px(236, dpi), scale_px(234, dpi), scale_px(206, dpi), scale_px(34, dpi),
            hwnd, (HMENU)(INT_PTR)IDC_BTN_AUTO, hInst, NULL);
        SendMessageW(g_btn_auto, WM_SETFONT, (WPARAM)g_font_norm, TRUE);

        g_btn_dir = CreateWindowExW(0, L"BUTTON", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            scale_px(18, dpi), scale_px(278, dpi), scale_px(206, dpi), scale_px(34, dpi),
            hwnd, (HMENU)(INT_PTR)IDC_BTN_OPENDIR, hInst, NULL);
        SendMessageW(g_btn_dir, WM_SETFONT, (WPARAM)g_font_norm, TRUE);

        g_btn_uninst = CreateWindowExW(0, L"BUTTON", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            scale_px(236, dpi), scale_px(278, dpi), scale_px(206, dpi), scale_px(34, dpi),
            hwnd, (HMENU)(INT_PTR)IDC_BTN_UNINSTALL, hInst, NULL);
        SendMessageW(g_btn_uninst, WM_SETFONT, (WPARAM)g_font_norm, TRUE);

        refresh_ui_status();
        SetTimer(hwnd, IDT_STATUS_TIMER, 1200, NULL);
        return 0;
    }

    case WM_TIMER:
        if (wParam == IDT_STATUS_TIMER) {
            refresh_ui_status();
        }
        return 0;

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    }

    case WM_COMMAND: {
        WORD id = LOWORD(wParam);
        if (id == IDC_BTN_LANG) {
            g_is_zh = !g_is_zh;
            refresh_ui_status();
            InvalidateRect(hwnd, NULL, TRUE);
        } else if (id == IDC_BTN_INSTALL) {
            wchar_t cur_exe[MAX_PATH] = {0};
            wchar_t inst_dir[MAX_PATH] = {0};
            wchar_t inst_exe[MAX_PATH] = {0};
            GetModuleFileNameW(NULL, cur_exe, MAX_PATH - 1);
            get_install_paths(inst_dir, MAX_PATH, inst_exe, MAX_PATH);
            if (perform_install(hwnd, FALSE) == 0 && inst_exe[0] != L'\0' && _wcsicmp(cur_exe, inst_exe) != 0) {
                /* Hand off UI to the installed copy so this downloaded folder can be deleted immediately */
                g_relaunch_installed_ui = TRUE;
                DestroyWindow(hwnd);
                return 0;
            }
            refresh_ui_status();
        } else if (id == IDC_BTN_TOGGLE) {
            if (is_daemon_running()) {
                stop_running_instance(2000);
            } else {
                start_daemon_process(NULL);
            }
            refresh_ui_status();
        } else if (id == IDC_BTN_AUTO) {
            BOOL cur = is_autostart_enabled();
            set_autostart_for_exe(NULL, !cur);
            refresh_ui_status();
        } else if (id == IDC_BTN_OPENDIR) {
            wchar_t dir[MAX_PATH] = {0};
            if (get_install_paths(dir, MAX_PATH, NULL, 0)) {
                ShellExecuteW(hwnd, L"open", dir, NULL, NULL, SW_SHOWNORMAL);
            }
        } else if (id == IDC_BTN_UNINSTALL) {
            BOOL self_del = FALSE;
            int rc = perform_uninstall(hwnd, FALSE, &self_del);
            if (rc == 0) {
                if (self_del) {
                    DestroyWindow(hwnd);
                } else {
                    refresh_ui_status();
                }
            }
        }
        return 0;
    }

    case WM_DESTROY:
        KillTimer(hwnd, IDT_STATUS_TIMER);
        if (g_font_title) { DeleteObject(g_font_title); g_font_title = NULL; }
        if (g_font_bold)  { DeleteObject(g_font_bold);  g_font_bold = NULL; }
        if (g_font_norm)  { DeleteObject(g_font_norm);  g_font_norm = NULL; }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static int run_ui(HINSTANCE hInst) {
    HWND existing = FindWindowW(UI_WND_CLASS, NULL);
    if (existing) {
        if (IsIconic(existing)) ShowWindow(existing, SW_RESTORE);
        SetForegroundWindow(existing);
        return 0;
    }

    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = UiWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = UI_WND_CLASS;
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON));
    wc.hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON,
                                   GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    RegisterClassExW(&wc);

    int dpi = get_window_dpi(NULL);
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc = {0, 0, scale_px(460, dpi), scale_px(330, dpi)};
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    int win_w = rc.right - rc.left;
    int win_h = rc.bottom - rc.top;

    int scr_w = GetSystemMetrics(SM_CXSCREEN);
    int scr_h = GetSystemMetrics(SM_CYSCREEN);
    int pos_x = (scr_w > win_w) ? (scr_w - win_w) / 2 : CW_USEDEFAULT;
    int pos_y = (scr_h > win_h) ? (scr_h - win_h) / 2 : CW_USEDEFAULT;

    HWND hwnd = CreateWindowExW(
        0, UI_WND_CLASS, APP_DISPLAY_NAME, style,
        pos_x, pos_y, win_w, win_h,
        NULL, NULL, hInst, NULL
    );
    if (!hwnd) return 1;

    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    UnregisterClassW(UI_WND_CLASS, hInst);

    if (g_relaunch_installed_ui) {
        wchar_t inst_dir[MAX_PATH] = {0};
        wchar_t inst_exe[MAX_PATH] = {0};
        if (get_install_paths(inst_dir, MAX_PATH, inst_exe, MAX_PATH)) {
            wchar_t cmd[MAX_PATH + 32] = {0};
            wcscpy_s(cmd, MAX_PATH + 32, L"\"");
            wcscat_s(cmd, MAX_PATH + 32, inst_exe);
            wcscat_s(cmd, MAX_PATH + 32, g_is_zh ? L"\" --ui --lang zh" : L"\" --ui --lang en");
            STARTUPINFOW si = {0};
            PROCESS_INFORMATION pi = {0};
            si.cb = sizeof(si);
            if (CreateProcessW(inst_exe, cmd, NULL, NULL, FALSE, 0, NULL, inst_dir, &si, &pi)) {
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
            }
        }
    }
    return 0;
}

static void show_cli_help(void) {
    MessageBoxW(NULL, T()->help_body, T()->help_title, MB_ICONINFORMATION | MB_OK);
}

/* ======================== 4. Entry Point ======================== */

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmdLine, int nShowCmd) {
    (void)hPrev;
    (void)nShowCmd;

    init_language(lpCmdLine);

    if (lpCmdLine && lpCmdLine[0] != L'\0') {
        BOOL quiet = (wcsstr(lpCmdLine, L"--quiet") != NULL || wcsstr(lpCmdLine, L"-q") != NULL);

        if (wcsstr(lpCmdLine, L"--help") || wcsstr(lpCmdLine, L"-h") || wcsstr(lpCmdLine, L"/?")) {
            show_cli_help();
            return 0;
        }
        if (wcsstr(lpCmdLine, L"--daemon") || wcsstr(lpCmdLine, L"--start")) {
            return run_daemon(hInst);
        }
        if (wcsstr(lpCmdLine, L"--stop") || wcsstr(lpCmdLine, L"-s")) {
            stop_running_instance(3000);
            return 0;
        }
        if (wcsstr(lpCmdLine, L"--uninstall")) {
            BOOL self_del = FALSE;
            int rc = perform_uninstall(NULL, quiet, &self_del);
            return (rc < 0) ? 0 : rc;
        }
        if (wcsstr(lpCmdLine, L"--install")) {
            return perform_install(NULL, quiet);
        }
        if (wcsstr(lpCmdLine, L"--no-autostart")) {
            BOOL ok = set_autostart_for_exe(NULL, FALSE);
            if (!quiet) {
                MessageBoxW(NULL, ok ? T()->msg_auto_off_ok : T()->msg_auto_off_err,
                            APP_DISPLAY_NAME, (ok ? MB_ICONINFORMATION : MB_ICONERROR) | MB_OK);
            }
            return ok ? 0 : 1;
        }
        if (wcsstr(lpCmdLine, L"--autostart")) {
            BOOL ok = set_autostart_for_exe(NULL, TRUE);
            start_daemon_process(NULL);
            if (!quiet) {
                MessageBoxW(NULL, ok ? T()->msg_auto_on_ok : T()->msg_auto_on_err,
                            APP_DISPLAY_NAME, (ok ? MB_ICONINFORMATION : MB_ICONERROR) | MB_OK);
            }
            return ok ? 0 : 1;
        }
        if (wcsstr(lpCmdLine, L"--ui")) {
            return run_ui(hInst);
        }
    }

    return run_ui(hInst);
}
