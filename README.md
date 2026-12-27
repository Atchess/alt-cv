# alt-cv

**[English](#english) | [简体中文](#简体中文)**

---

<a id="english"></a>

## English

Ultra-lightweight native Win32 keyboard hook utility that **remaps `Left Alt + C / V` to Copy & Paste** — bringing ergonomic macOS `Command + C / V` thumb shortcuts to Windows while **preserving `Alt + Tab` window switching** and **Terminal `Ctrl + C` (`SIGINT`) process interruption**.

A single standalone `.exe` (~150 KB, zero runtime dependencies) packs an **English-by-default bilingual (EN/中文) native Win32 UI**, **formal per-user installer & Windows Settings uninstaller**, **CLI**, and an **ultra-minimal background hook daemon**.

### Features

- **Featherweight Background Daemon (0% CPU & ~1 MB RAM)**: `--daemon` sleeps inside the kernel via `GetMessageW` with zero windows, zero tray icons, zero network calls, and zero polling.
- **English Default + Bilingual Toggle**: Starts in **English** by default; includes a live **中文 / English** toggle button in the top-right corner of the UI and accepts `--lang zh|en` on the CLI.
- **Formal Installation & Windows Settings Integration**:
  - Installs cleanly to `%LOCALAPPDATA%\Programs\AltCV\alt_cv.exe` (no UAC prompt required).
  - Creates a **Start Menu shortcut** (press `Win` and search `Alt+C/V` anytime).
  - Registers in **Windows Settings → Apps → Installed apps** with native **Modify** (opens Control Panel) and **Uninstall** (cleans all registry entries, shortcuts, and self-deletes the install folder with zero residue) actions.
- **Surgical Remapping, Zero Side Effects**:
  - Intercepts **only** `Left Alt + C` (Copy) and `Left Alt + V` (Paste).
  - Keeps `Alt + Tab`, `Alt + F4`, `Ctrl + Alt + C`, `Alt + Shift + C`, and `Right Alt` **100% untouched**.
  - Uses modifier-overlap (`Ctrl/Shift` down before `Left Alt` up) to prevent menu-bar activation flashes without sending any dummy virtual key that could clear terminal selections, supporting seamless **`Left Alt` held down across `C` → `Tab` (switch window) → `V` (paste)**.
- **Smart Terminal Adaptation (by Win32 window class, zero `OpenProcess` overhead)**:
  - **Windows Terminal & Classic Console** (`CASCADIA_HOSTING_WINDOW_CLASS` & `ConsoleWindowClass`, hosting PowerShell / CMD / WSL): sends `Ctrl + Insert` (Copy) and `Shift + Insert` (Paste) — works in both terminal panes and search/command palette inputs, avoids global `Ctrl+Shift+C` hotkey conflicts, and **never accidentally sends `SIGINT` to kill your running command**.
  - **All Other Apps**: sends standard `Ctrl + C / V`.
  - Physical **`Ctrl + C`** is never intercepted and continues to send `SIGINT` in all terminals.

### Download, Install & Uninstall

1. **Install**: Download `alt_cv.exe` from **[Releases](https://github.com/Atchess/alt-cv/releases)**, double-click it to open the Control Panel, and click **"Install & Enable"** (you can delete the downloaded file afterwards).
2. **Zero-Residue Uninstall** (any of):
   - **Windows Settings → Apps → Installed apps** → **Alt+C/V Copy & Paste** → **Uninstall**;
   - Control Panel UI → **"Uninstall..."**;
   - CLI: `alt_cv.exe --uninstall [--quiet]`.

### Command-Line Usage (CLI)

```powershell
.\alt_cv.exe                        # Open graphical Control Panel in English (same as --ui)
.\alt_cv.exe --ui --lang zh         # Open Control Panel in Chinese
.\alt_cv.exe --install [--quiet]    # Install to %LOCALAPPDATA%\Programs\AltCV, register Start Menu & Windows Settings, and start hook
.\alt_cv.exe --uninstall [--quiet]  # Uninstall completely and remove registry entries, shortcuts & install directory
.\alt_cv.exe --daemon               # Run background hook silently (0 UI, ~1MB RAM)
.\alt_cv.exe --stop                 # Stop running background hook
.\alt_cv.exe --autostart            # Enable login autostart
.\alt_cv.exe --no-autostart         # Disable login autostart
.\alt_cv.exe --help                 # Show CLI usage help
```

> **Elevated Windows Note**: Due to Windows UIPI security isolation, non-elevated processes cannot inject keys into elevated ("Run as administrator") windows. To use `Left Alt + C/V` inside Administrator terminals, open the install folder, right-click `alt_cv.exe` → Properties → Compatibility → check **Run this program as an administrator**.

---

<a id="简体中文"></a>

## 简体中文

极简、正式、超低占用的 Windows 原生键盘钩子工具 —— **仅将 `Left Alt + C / V` 映射为复制与粘贴**，在 Windows 上获得接近 macOS `Command + C / V` 的大拇指操作手感，同时**完整保留 `Alt + Tab` 切窗口**与**终端 `Ctrl + C` 中断进程 (`SIGINT`)** 的原生习惯。

单个 `.exe` 同时集成 **默认英文的中英双语图形管理面板 (UI)**、**标准系统安装/卸载器（支持从 Windows 设置中直接卸载）**、**命令行 (CLI)** 与 **后台零界面低级键盘钩子**。

### 核心特性

- **后台极致轻量（0% CPU & ~1 MB 内存）**：后台守护进程 (`--daemon`) 基于 `GetMessageW` 内核态阻塞休眠，不建 GUI 窗口、无托盘图标、不联网、无后台轮询。
- **默认英文 + 中英一键切换**：启动默认显示 **English**，图形面板右上角点击 **「中文」** 即可实时切换中文界面，命令行亦可通过 `--lang zh` 指定中文。
- **正式系统级安装与卸载**：
  - 一键安装到 Windows 用户标准程序目录 `%LOCALAPPDATA%\Programs\AltCV\alt_cv.exe`。
  - 自动创建 **开始菜单快捷方式**（按 `Win` 键搜索 `Alt+C/V` 随时调出管理面板）。
  - 自动注册到 **Windows 设置 → 应用 → 已安装的应用**，可直接在系统设置中点击 **「修改 / Modify」** 或 **「卸载 / Uninstall」**。
- **精准映射与原生终端适配**：仅拦截 `Left Alt + C / V`，完整保留 `Alt + Tab` 等全部快捷键，并在 Windows Terminal 与传统 CMD / PowerShell 控制台中自动分流复制粘贴指令，保留物理 `Ctrl + C` 中断进程。

### 命令行用法 (CLI)

```powershell
.\alt_cv.exe                        # 打开图形管理面板（默认英文，右上角可切中文）
.\alt_cv.exe --ui --lang zh         # 直接以中文打开图形管理面板
.\alt_cv.exe --install [--quiet]    # 正式安装并启用后台钩子与开机自启
.\alt_cv.exe --uninstall [--quiet]  # 彻底卸载并清除注册表、快捷方式与安装目录
.\alt_cv.exe --daemon               # 静默启动后台键盘钩子
.\alt_cv.exe --stop                 # 停止正在运行的后台键盘钩子
.\alt_cv.exe --autostart            # 开启开机自启动
.\alt_cv.exe --no-autostart         # 关闭开机自启动
.\alt_cv.exe --help                 # 查看帮助说明
```

---

## Build from Source / 从源码编译

Supports **Microsoft MSVC (`rc.exe` + `cl.exe`)** and **MinGW-w64 (`windres` + `gcc`)**. Run `build.bat` or compile manually:

```bat
:: Microsoft MSVC (static CRT, zero VC++ Redistributable dependency)
rc /nologo /fo alt_cv.res alt_cv.rc
cl /nologo /O1 /MT /W4 /WX /utf-8 alt_cv.c alt_cv.res /link /SUBSYSTEM:WINDOWS /MANIFEST:NO

:: MinGW-w64 GCC
windres alt_cv.rc -O coff -o alt_cv.res.o
gcc -Wall -Wextra -Os -s -municode -mwindows alt_cv.c alt_cv.res.o -o alt_cv.exe -luser32 -lgdi32 -ladvapi32 -lshell32 -lole32 -luuid
```

## License

MIT
