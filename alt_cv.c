/*
 * alt_cv.c - 极简零界面 Windows 原生键盘钩子：仅将 Left Alt + C / V 映射为复制 / 粘贴
 *
 * 编译命令 (GCC / MinGW):
 *   gcc -O2 -Os -s -municode -mwindows alt_cv.c -o alt_cv.exe -luser32 -lkernel32
 *
 * 使用方法:
 *   启动钩子: 双击 alt_cv.exe (后台静默运行，无窗口、无托盘、0% CPU、~1MB 内存)
 *   退出钩子: alt_cv.exe --stop
 */

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>

#define MSG_WND_CLASS L"AltCV_MessageOnly_Window"
#define MUTEX_NAME    L"Local\\AltCV_SingleInstance_Mutex"

/* AutoHotkey 同款菜单屏蔽虚拟键码 (未分配 VK，用于阻止松开 Alt 时激活软件顶部菜单栏) */
#define VK_MENU_MASK  0xE8

typedef enum {
    TARGET_NORMAL = 0,          /* 普通软件: 发送 Ctrl+C / Ctrl+V */
    TARGET_MODERN_TERMINAL = 1, /* 现代终端 (Windows Terminal 等): 发送 Ctrl+Shift+C / V，绝不误发 SIGINT */
    TARGET_CLASSIC_CONSOLE = 2  /* 传统终端 (CMD/conhost/Git Bash/PuTTY): 发送 Ctrl+Insert / Shift+Insert */
} TargetKind;

static HHOOK g_hook = NULL;
static BOOL  g_swallow_c_up = FALSE;
static BOOL  g_swallow_v_up = FALSE;

/* 不区分大小写的宽字符后缀匹配，用于识别进程名 */
static BOOL ends_with_icase(const wchar_t *str, const wchar_t *suffix) {
    size_t len_s = wcslen(str);
    size_t len_suf = wcslen(suffix);
    if (len_s < len_suf) return FALSE;
    return _wcsicmp(str + len_s - len_suf, suffix) == 0;
}

/* 识别当前前台窗口类型（仅在按下 Left Alt + C/V 瞬间调用一次） */
static TargetKind detect_foreground_target(void) {
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) return TARGET_NORMAL;

    wchar_t cls[128] = {0};
    if (GetClassNameW(hwnd, cls, 127) > 0) {
        /* Windows Terminal 窗口类 */
        if (wcscmp(cls, L"CASCADIA_HOSTING_WINDOW_CLASS") == 0) {
            return TARGET_MODERN_TERMINAL;
        }
        /* 传统 CMD/PowerShell (conhost)、Git Bash (mintty)、PuTTY */
        if (wcscmp(cls, L"ConsoleWindowClass") == 0 ||
            wcscmp(cls, L"mintty") == 0 ||
            wcscmp(cls, L"PuTTY") == 0) {
            return TARGET_CLASSIC_CONSOLE;
        }
    }

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != 0) {
        HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (hProc) {
            wchar_t path[MAX_PATH] = {0};
            DWORD sz = MAX_PATH;
            BOOL ok = QueryFullProcessImageNameW(hProc, 0, path, &sz);
            CloseHandle(hProc);
            if (ok) {
                if (ends_with_icase(path, L"\\WindowsTerminal.exe") ||
                    ends_with_icase(path, L"\\wezterm-gui.exe") ||
                    ends_with_icase(path, L"\\alacritty.exe") ||
                    ends_with_icase(path, L"\\Tabby.exe") ||
                    ends_with_icase(path, L"\\Hyper.exe") ||
                    ends_with_icase(path, L"\\warp.exe")) {
                    return TARGET_MODERN_TERMINAL;
                }
                if (ends_with_icase(path, L"\\conhost.exe") ||
                    ends_with_icase(path, L"\\mintty.exe") ||
                    ends_with_icase(path, L"\\putty.exe")) {
                    return TARGET_CLASSIC_CONSOLE;
                }
            }
        }
    }

    return TARGET_NORMAL;
}

/* 向 INPUT 数组中追加一个按键事件 */
static void push_key(INPUT *arr, int *count, WORD vk, BOOL key_up) {
    INPUT *in = &arr[(*count)++];
    ZeroMemory(in, sizeof(INPUT));
    in->type = INPUT_KEYBOARD;
    in->ki.wVk = vk;
    in->ki.wScan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    in->ki.dwFlags = key_up ? KEYEVENTF_KEYUP : 0;
    if (vk == VK_INSERT || vk == VK_RMENU || vk == VK_RCONTROL) {
        in->ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
    }
}

/* 原子注入复制或粘贴快捷键，同时屏蔽 Alt 菜单栏激活并保持物理 Alt 按住状态 */
static void send_copy_or_paste(BOOL is_copy, TargetKind kind) {
    INPUT inputs[16];
    int n = 0;

    /* 1. 发送未分配掩码键 0xE8 并临时抬起 Left Alt，防止触发窗口顶部菜单栏 */
    push_key(inputs, &n, VK_MENU_MASK, FALSE);
    push_key(inputs, &n, VK_MENU_MASK, TRUE);
    push_key(inputs, &n, VK_LMENU, TRUE);

    /* 2. 根据目标窗口发送对应的复制/粘贴组合键 */
    if (kind == TARGET_MODERN_TERMINAL) {
        /* Ctrl + Shift + C / V */
        WORD key = is_copy ? 'C' : 'V';
        push_key(inputs, &n, VK_LCONTROL, FALSE);
        push_key(inputs, &n, VK_LSHIFT, FALSE);
        push_key(inputs, &n, key, FALSE);
        push_key(inputs, &n, key, TRUE);
        push_key(inputs, &n, VK_LSHIFT, TRUE);
        push_key(inputs, &n, VK_LCONTROL, TRUE);
    } else if (kind == TARGET_CLASSIC_CONSOLE) {
        /* Copy: Ctrl + Insert | Paste: Shift + Insert */
        WORD mod = is_copy ? VK_LCONTROL : VK_LSHIFT;
        push_key(inputs, &n, mod, FALSE);
        push_key(inputs, &n, VK_INSERT, FALSE);
        push_key(inputs, &n, VK_INSERT, TRUE);
        push_key(inputs, &n, mod, TRUE);
    } else {
        /* 普通窗口: Ctrl + C / V */
        WORD key = is_copy ? 'C' : 'V';
        push_key(inputs, &n, VK_LCONTROL, FALSE);
        push_key(inputs, &n, key, FALSE);
        push_key(inputs, &n, key, TRUE);
        push_key(inputs, &n, VK_LCONTROL, TRUE);
    }

    /* 3. 恢复 Left Alt 按下状态（支持按住 Alt 连续按 C -> Tab -> V），并用 0xE8 屏蔽后续松开 Alt 时的菜单激活 */
    push_key(inputs, &n, VK_LMENU, FALSE);
    push_key(inputs, &n, VK_MENU_MASK, FALSE);
    push_key(inputs, &n, VK_MENU_MASK, TRUE);

    SendInput((UINT)n, inputs, sizeof(INPUT));
}

/* 判断是否【仅有】左侧 Alt 处于按下状态（排除 Ctrl+Alt+C、Alt+Shift+C、Win+Alt+C、右Alt 等组合键） */
static BOOL is_only_left_alt_down(void) {
    if (!(GetAsyncKeyState(VK_LMENU) & 0x8000))   return FALSE;
    if (GetAsyncKeyState(VK_LCONTROL) & 0x8000)   return FALSE;
    if (GetAsyncKeyState(VK_RCONTROL) & 0x8000)   return FALSE;
    if (GetAsyncKeyState(VK_LSHIFT) & 0x8000)     return FALSE;
    if (GetAsyncKeyState(VK_RSHIFT) & 0x8000)     return FALSE;
    if (GetAsyncKeyState(VK_RMENU) & 0x8000)      return FALSE;
    if (GetAsyncKeyState(VK_LWIN) & 0x8000)       return FALSE;
    if (GetAsyncKeyState(VK_RWIN) & 0x8000)       return FALSE;
    return TRUE;
}

static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        KBDLLHOOKSTRUCT *kbd = (KBDLLHOOKSTRUCT *)lParam;

        /* 忽略模拟注入的按键，避免拦截自己发出的 SendInput */
        if (!(kbd->flags & LLKHF_INJECTED)) {
            BOOL is_down = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);
            BOOL is_up   = (wParam == WM_KEYUP   || wParam == WM_SYSKEYUP);

            if (kbd->vkCode == 'C') {
                if (is_down && is_only_left_alt_down()) {
                    g_swallow_c_up = TRUE;
                    send_copy_or_paste(TRUE, detect_foreground_target());
                    return 1; /* 吞掉物理 C 按下事件 */
                }
                if (is_up && g_swallow_c_up) {
                    g_swallow_c_up = FALSE;
                    return 1; /* 吞掉物理 C 抬起事件 */
                }
            } else if (kbd->vkCode == 'V') {
                if (is_down && is_only_left_alt_down()) {
                    g_swallow_v_up = TRUE;
                    send_copy_or_paste(FALSE, detect_foreground_target());
                    return 1; /* 吞掉物理 V 按下事件 */
                }
                if (is_up && g_swallow_v_up) {
                    g_swallow_v_up = FALSE;
                    return 1; /* 吞掉物理 V 抬起事件 */
                }
            }
        }
    }
    return CallNextHookEx(g_hook, nCode, wParam, lParam);
}

static LRESULT CALLBACK MsgWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CLOSE || msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmdLine, int nShowCmd) {
    (void)hPrev;
    (void)nShowCmd;

    /* 支持命令行 --stop 优雅退出后台钩子 */
    if (lpCmdLine && (wcsstr(lpCmdLine, L"--stop") || wcsstr(lpCmdLine, L"-s"))) {
        HWND existing = FindWindowExW(HWND_MESSAGE, NULL, MSG_WND_CLASS, NULL);
        if (existing) {
            PostMessageW(existing, WM_CLOSE, 0, 0);
        }
        return 0;
    }

    /* 单实例锁，防止重复双击启动多个进程 */
    HANDLE hMutex = CreateMutexW(NULL, TRUE, MUTEX_NAME);
    if (!hMutex || GetLastError() == ERROR_ALREADY_EXISTS) {
        if (hMutex) CloseHandle(hMutex);
        return 0;
    }

    /* 创建仅收消息的隐藏节点 (HWND_MESSAGE)，无任何界面或任务栏图标，仅用于接收 --stop 退出信号 */
    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MsgWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = MSG_WND_CLASS;
    RegisterClassExW(&wc);
    HWND hMsgWnd = CreateWindowExW(0, MSG_WND_CLASS, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, hInst, NULL);

    /* 挂载全局底层键盘钩子 */
    g_hook = SetWindowsHookExW(WH_KEYBOARD_LL, LowLevelKeyboardProc, hInst, 0);
    if (!g_hook) {
        if (hMsgWnd) DestroyWindow(hMsgWnd);
        CloseHandle(hMutex);
        return 1;
    }

    /* 内核态阻塞等待消息：平时线程完全休眠，CPU 占用严格为 0% */
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    UnhookWindowsHookEx(g_hook);
    if (hMsgWnd) DestroyWindow(hMsgWnd);
    ReleaseMutex(hMutex);
    CloseHandle(hMutex);
    return 0;
}
