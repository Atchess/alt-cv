# alt-cv

极简、零界面、超低占用的 Windows 原生键盘钩子小工具 —— **仅将 `Left Alt + C / V` 映射为复制与粘贴**，在 Windows 上获得接近 macOS `Command + C / V` 的大拇指操作手感，同时**保留 `Alt + Tab` 切窗口**与**终端 `Ctrl + C` 中断进程 (`SIGINT`)** 的原生习惯。

## 特性

- **极致轻量**：纯 C 调用 Win32 原生 API (`WH_KEYBOARD_LL`)，单文件仅 **~20 KB**，无窗口、无托盘、不联网、零本地临时文件。
- **0% CPU & ~1 MB 内存**：基于 `GetMessageW` 内核态阻塞休眠，无任何后台轮询。
- **精准映射，零副作用**：
  - **仅拦截** `Left Alt + C`（复制）与 `Left Alt + V`（粘贴）。
  - `Alt + Tab`、`Alt + F4`、`Ctrl + Alt + C`、`Alt + Shift + C`、`Right Alt` 等原有快捷键 **100% 原样保留**。
  - 内置 `0xE8` 掩码防菜单闪烁机制，支持**按住 `Left Alt` 不松手连续按 `C` → `Tab`（切窗口）→ `V`（粘贴）**。
- **原生终端适配（仅通过系统窗口类名识别，零进程句柄开销）**：
  - **Windows Terminal**（`CASCADIA_HOSTING_WINDOW_CLASS`，含其中的 PowerShell / CMD / WSL）：转换为 `Ctrl + Shift + C / V`，即使未选中文本空按也**不会误发 `SIGINT` 杀掉运行中的命令**。
  - **传统控制台**（`ConsoleWindowClass`，独立 CMD / PowerShell 窗口）：转换为 `Ctrl + Insert`（复制）/ `Shift + Insert`（粘贴）。
  - **其他所有软件**：转换为标准 `Ctrl + C / V`。
  - 左下角物理 **`Ctrl + C`** 全程不拦截，在终端中依然用于中断进程。
- **自包含开机自启与一键无残留卸载**：内置开机自启管理及完整资源清理参数，不写任何 AppData 或系统目录垃圾。

## 下载安装

可直接前往 **[Releases](https://github.com/Atchess/alt-cv/releases)** 页面下载由 GitHub Actions 官方 `windows-latest` Runner（Microsoft MSVC 静态链接编译，零运行库依赖）自动构建的 `alt-cv-windows-x64.zip` 或单文件 `alt_cv.exe`。

## 使用与卸载

建议先将 `alt_cv.exe` 放到固定目录（例如 `C:\Tools\alt-cv\alt_cv.exe`），再开启自启动：

```powershell
# 1. 静默启动后台钩子（或直接双击 alt_cv.exe）
.\alt_cv.exe

# 2. 开启开机自启动（写入 HKCU\...\Run\AltCV，并自动确保后台已运行）
.\alt_cv.exe --autostart

# 3. 仅取消开机自启动（保持当前后台继续运行）
.\alt_cv.exe --no-autostart

# 4. 仅停止当前后台钩子（或双击 stop_alt_cv.bat）
.\alt_cv.exe --stop

# 5. 完整卸载与资源清理（或双击 uninstall.bat）
#    自动卸载内核键盘钩子、等待后台进程释放句柄退出，并清除注册表启动项，之后可直接删除文件夹
.\alt_cv.exe --uninstall
```

### 资源清单（零隐蔽残留）
本工具在系统中的全部资源仅包含：
- **运行时内存态对象**：1 个低级键盘钩子 (`WH_KEYBOARD_LL`)、1 个消息隐藏窗口 (`HWND_MESSAGE`)、1 个单实例命名互斥体 (`Local\AltCV_SingleInstance_Mutex`) —— 进程退出时全部自动释放。
- **持久化配置（仅执行 `--autostart` 时创建）**：当前用户注册表键 `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run` 下的字符串值 `AltCV` —— 执行 `--uninstall`（或 `--no-autostart`）即彻底移除。

> **管理员窗口提示**：受 Windows UIPI 安全隔离限制，若希望在「以管理员身份运行」的终端或程序中同样生效，可右键 `alt_cv.exe` → 属性 → 兼容性 → 勾选**以管理员身份运行此程序**。

## 从源码编译

支持微软官方 **MSVC (`cl.exe`)**、**MinGW-w64 (`gcc`)** 或 **Clang**，直接运行 `build.bat` 会自动按顺序检测编译器；也可手动执行：

```bat
:: Microsoft MSVC (静态链接 CRT，裸机零运行库依赖)
cl /nologo /O1 /MT /W4 /utf-8 alt_cv.c /link /SUBSYSTEM:WINDOWS

:: MinGW-w64 GCC
gcc -Wall -Wextra -Os -s -municode -mwindows alt_cv.c -o alt_cv.exe -luser32 -ladvapi32
```

## License

MIT
