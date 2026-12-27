# alt-cv

**[简体中文](#简体中文) | [English](#english)**

---

<a id="简体中文"></a>

## 简体中文

极简、正式、超低占用的 Windows 原生键盘钩子工具 —— **仅将 `Left Alt + C / V` 映射为复制与粘贴**，在 Windows 上获得接近 macOS `Command + C / V` 的大拇指操作手感，同时**完整保留 `Alt + Tab` 切窗口**与**终端 `Ctrl + C` 中断进程 (`SIGINT`)** 的原生习惯。

单个 `.exe` 同时集成 **中英双语图形管理面板 (UI)**、**标准系统安装/卸载器（支持从 Windows 设置中直接卸载）**、**命令行 (CLI)** 与 **后台零界面低级键盘钩子**。

### 核心特性

- **后台极致轻量（0% CPU & ~1 MB 内存）**：后台守护进程 (`--daemon`) 基于 `GetMessageW` 内核态阻塞休眠，不建 GUI 窗口、无托盘图标、不联网、无后台轮询。
- **中英双语支持**：自动检测系统界面语言，图形面板右上角支持一键实时切换 **中文 / English**，命令行亦可通过 `--lang zh|en` 指定语言。
- **正式系统级安装与卸载**：
  - 一键安装到 Windows 用户标准程序目录 `%LOCALAPPDATA%\Programs\AltCV\alt_cv.exe`（无需管理员弹窗）。
  - 自动创建 **开始菜单快捷方式**（按 `Win` 键搜索 `Alt+C/V` 随时调出管理面板）。
  - 自动注册到 **Windows 设置 → 应用 → 已安装的应用**，可直接在系统设置中点击 **「修改」**（调出管理界面）或 **「卸载」**（彻底清理所有资源与安装目录）。
- **精准映射，零副作用**：
  - **仅拦截** `Left Alt + C`（复制）与 `Left Alt + V`（粘贴）。
  - `Alt + Tab`、`Alt + F4`、`Ctrl + Alt + C`、`Alt + Shift + C`、`Right Alt` 等原有快捷键 **100% 原样保留**。
  - 内置 `0xE8` 掩码防菜单闪烁机制，支持**按住 `Left Alt` 不松手连续按 `C` → `Tab`（切窗口）→ `V`（粘贴）**。
- **原生终端适配（仅通过系统窗口类名识别，零进程句柄开销）**：
  - **Windows Terminal**（`CASCADIA_HOSTING_WINDOW_CLASS`，含其中的 PowerShell / CMD / WSL）：转换为 `Ctrl + Shift + C / V`，未选中文本空按也**绝不误发 `SIGINT` 杀掉运行中的命令**。
  - **传统控制台**（`ConsoleWindowClass`，独立 CMD / PowerShell 窗口）：转换为 `Ctrl + Insert`（复制）/ `Shift + Insert`（粘贴）。
  - **其他所有软件**：转换为标准 `Ctrl + C / V`。
  - 左下角物理 **`Ctrl + C`** 全程不拦截，在终端中依然用于中断进程。

### 下载、安装与卸载

1. **下载与安装**：前往 **[Releases](https://github.com/Atchess/alt-cv/releases)** 下载 `alt_cv.exe` 并双击打开管理面板，点击 **「一键安装并启用」** 即可（安装后原下载文件可删除）。
2. **无残留卸载**（任选其一）：
   - **Windows 设置 → 应用 → 已安装的应用** → 找到 **Alt+C/V Copy & Paste** → 点击 **卸载**；
   - 打开管理面板 → 点击 **「彻底卸载...」**；
   - 命令行执行 `alt_cv.exe --uninstall [--quiet]`。

### 命令行用法 (CLI)

```powershell
.\alt_cv.exe                        # 打开图形管理面板（同 --ui）
.\alt_cv.exe --ui --lang en         # 以英文界面打开管理面板
.\alt_cv.exe --install [--quiet]    # 正式安装到系统目录、创建开始菜单与系统卸载项并启动后台
.\alt_cv.exe --uninstall [--quiet]  # 彻底卸载并清除注册表、快捷方式与安装目录
.\alt_cv.exe --daemon               # 仅静默启动后台键盘钩子（便携模式 / 开机自启入口）
.\alt_cv.exe --stop                 # 停止正在运行的后台键盘钩子
.\alt_cv.exe --autostart            # 开启开机自启动
.\alt_cv.exe --no-autostart         # 关闭开机自启动
.\alt_cv.exe --help                 # 查看帮助说明
```

> **管理员窗口提示**：受 Windows UIPI 隔离限制，若希望在「以管理员身份运行」的终端或程序中同样生效，可在安装目录中右键 `alt_cv.exe` → 属性 → 兼容性 → 勾选**以管理员身份运行此程序**。

---

<a id="english"></a>

## English

Ultra-lightweight native Win32 keyboard hook utility that **remaps `Left Alt + C / V` to Copy & Paste** — bringing ergonomic macOS `Command + C / V` thumb shortcuts to Windows while **preserving `Alt + Tab` window switching** and **Terminal `Ctrl + C` (`SIGINT`) process interruption**.

A single standalone `.exe` (~145 KB, zero runtime dependencies) packs a **bilingual English/Chinese native Win32 UI**, **formal per-user installer & Windows Settings uninstaller**, **CLI**, and an **ultra-minimal background hook daemon**.

### Features

- **Featherweight Background Daemon (0% CPU & ~1 MB RAM)**: `--daemon` sleeps inside the kernel via `GetMessageW` with zero windows, zero tray icons, zero network calls, and zero polling.
- **English & Chinese Bilingual**: Automatically detects Windows display language on startup, includes a live **English / 中文** switcher button in the UI header, and accepts `--lang en|zh` on the CLI.
- **Formal Installation & Windows Settings Integration**:
  - Installs cleanly to `%LOCALAPPDATA%\Programs\AltCV\alt_cv.exe` (no UAC prompt required).
  - Creates a **Start Menu shortcut** (press `Win` and search `Alt+C/V` anytime).
  - Registers in **Windows Settings → Apps → Installed apps** with native **Modify** (opens control panel) and **Uninstall** (cleans all registry entries, shortcuts, and self-deletes the install folder with zero residue) actions.
- **Surgical Remapping, Zero Side Effects**:
  - Intercepts **only** `Left Alt + C` (Copy) and `Left Alt + V` (Paste).
  - Keeps `Alt + Tab`, `Alt + F4`, `Ctrl + Alt + C`, `Alt + Shift + C`, and `Right Alt` **100% untouched**.
  - Uses the `0xE8` menu-mask technique to prevent menu-bar activation flashes and supports seamless **`Left Alt` held down across `C` → `Tab` (switch window) → `V` (paste)**.
- **Smart Terminal Adaptation (by Win32 window class, zero `OpenProcess` overhead)**:
  - **Windows Terminal** (`CASCADIA_HOSTING_WINDOW_CLASS`, hosting PowerShell / CMD / WSL): sends `Ctrl + Shift + C / V` so pressing `Left Alt + C` without a selection **never accidentally sends `SIGINT` to kill your running command**.
  - **Classic Console** (`ConsoleWindowClass`, standalone CMD / PowerShell): sends `Ctrl + Insert` (Copy) / `Shift + Insert` (Paste).
  - **All Other Apps**: sends standard `Ctrl + C / V`.
  - Physical **`Ctrl + C`** is never intercepted and continues to send `SIGINT` in all terminals.

### Download, Install & Uninstall

1. **Install**: Download `alt_cv.exe` from **[Releases](https://github.com/Atchess/alt-cv/releases)**, double-click it to open the Control Panel, and click **"Install & Enable"**.
2. **Zero-Residue Uninstall** (any of):
   - **Windows Settings → Apps → Installed apps** → **Alt+C/V Copy & Paste** → **Uninstall**;
   - Control Panel UI → **"Uninstall..."**;
   - CLI: `alt_cv.exe --uninstall [--quiet]`.

### Command-Line Usage (CLI)

```powershell
.\alt_cv.exe                        # Open graphical Control Panel (same as --ui)
.\alt_cv.exe --ui --lang en         # Open Control Panel in English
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
