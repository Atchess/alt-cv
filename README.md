# alt-cv

极简、正式、超低占用的 Windows 原生键盘钩子工具 —— **仅将 `Left Alt + C / V` 映射为复制与粘贴**，在 Windows 上获得接近 macOS `Command + C / V` 的大拇指操作手感，同时**完整保留 `Alt + Tab` 切窗口**与**终端 `Ctrl + C` 中断进程 (`SIGINT`)** 的原生习惯。

单个 `.exe` 同时集成 **原生图形管理面板 (UI)**、**标准系统安装/卸载器（支持从 Windows 设置中直接卸载）**、**命令行 (CLI)** 与 **后台零界面低级键盘钩子**。

## 特性

- **后台极致轻量（0% CPU & ~1 MB 内存）**：后台守护进程 (`--daemon`) 基于 `GetMessageW` 内核态阻塞休眠，不建 GUI 窗口、无托盘图标、不联网、无后台轮询。
- **正式系统级安装与卸载（告别随便放目录忘掉位置）**：
  - 一键安装到 Windows 用户标准程序目录 `%LOCALAPPDATA%\Programs\AltCV\alt_cv.exe`（无需管理员弹窗）。
  - 自动创建 **开始菜单快捷方式**（按 `Win` 键搜索 `Alt+C/V` 即可随时调出管理面板）。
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

## 下载与图形界面安装 (UI)

1. 前往 **[Releases](https://github.com/Atchess/alt-cv/releases)** 下载最新的 `alt_cv.exe`（由 GitHub Actions 官方 `windows-latest` Runner 使用 Microsoft MSVC 静态编译，零运行库依赖）。
2. **直接双击 `alt_cv.exe`** 打开图形管理面板：
   - 点击 **「一键安装并启用」** 即可自动安装到 `%LOCALAPPDATA%\Programs\AltCV`、创建开始菜单快捷方式、开启开机自启并在后台生效（下载包随后可直接删掉）。
   - 面板中可随时查看实时状态、启停后台钩子、开关开机自启、打开安装目录或一键彻底卸载。

## 卸载方式（零残留）

任选以下任意一种方式即可完成 100% 无残留卸载：
1. **从 Windows 系统设置卸载**：打开 **Windows 设置 → 应用 → 已安装的应用**，找到 **Alt+C/V Copy & Paste**，点击 **卸载**（点击 **修改** 则会打开管理面板）。
2. **从图形面板卸载**：按 `Win` 搜索打开 **Alt+C/V Copy & Paste**，点击 **「彻底卸载...」**。
3. **从命令行卸载**：执行 `alt_cv.exe --uninstall`（加 `--quiet` 可无弹窗静默卸载）。

卸载程序会自动停止并等待后台钩子释放内核句柄、移除开机自启注册表项 (`HKCU\...\Run\AltCV`)、移除系统应用注册项 (`HKCU\...\Uninstall\AltCV`)、删除开始菜单快捷方式，并自动清理 `%LOCALAPPDATA%\Programs\AltCV` 安装目录。

## 命令行用法 (CLI)

```powershell
# 打开图形管理面板（同直接双击）
.\alt_cv.exe
.\alt_cv.exe --ui

# 命令行一键正式安装（自动写入系统目录、开始菜单、Windows 设置卸载项、开机自启并启动后台）
.\alt_cv.exe --install
.\alt_cv.exe --install --quiet

# 仅静默启动后台键盘钩子（便携模式或开机自启调用，0 界面、~1MB 内存）
.\alt_cv.exe --daemon

# 停止正在运行的后台键盘钩子
.\alt_cv.exe --stop

# 单独开启 / 关闭开机自启动
.\alt_cv.exe --autostart
.\alt_cv.exe --no-autostart

# 彻底卸载并清理所有系统资源与安装目录
.\alt_cv.exe --uninstall
.\alt_cv.exe --uninstall --quiet

# 查看命令行帮助
.\alt_cv.exe --help
```

> **管理员窗口提示**：受 Windows UIPI 安全隔离限制，若希望在「以管理员身份运行」的终端或程序中同样生效，可在安装后打开安装目录，右键 `alt_cv.exe` → 属性 → 兼容性 → 勾选**以管理员身份运行此程序**。

## 从源码编译

支持微软官方 **MSVC (`rc.exe` + `cl.exe`)** 或 **MinGW-w64 (`windres` + `gcc`)**，直接运行 `build.bat` 会自动检测编译器；也可手动执行：

```bat
:: Microsoft MSVC (静态链接 CRT，裸机零运行库依赖)
rc /nologo /fo alt_cv.res alt_cv.rc
cl /nologo /O1 /MT /W4 /WX /utf-8 alt_cv.c alt_cv.res /link /SUBSYSTEM:WINDOWS /MANIFEST:NO

:: MinGW-w64 GCC
windres alt_cv.rc -O coff -o alt_cv.res.o
gcc -Wall -Wextra -Os -s -municode -mwindows alt_cv.c alt_cv.res.o -o alt_cv.exe -luser32 -lgdi32 -ladvapi32 -lshell32 -lole32 -luuid
```

## License

MIT
