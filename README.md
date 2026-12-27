# alt-cv

极简、零界面、超低占用的 Windows 原生键盘钩子小工具 —— **仅将 `Left Alt + C / V` 映射为复制与粘贴**，在 Windows 上获得接近 macOS `Command + C / V` 的大拇指操作手感，同时**完全保留 `Alt + Tab` 切窗口**与**终端 `Ctrl + C` 中断进程 (`SIGINT`)** 的原生习惯。

## 特性

- **极致轻量**：纯 C 调用 Win32 原生 API (`WH_KEYBOARD_LL`)，单文件编译仅 **~18.5 KB**，无窗口、无托盘、不联网。
- **0% CPU & ~1 MB 内存**：基于 `GetMessageW` 内核态事件阻塞休眠，无任何后台轮询。
- **精准映射，零副作用**：
  - **仅拦截** `Left Alt + C`（复制）与 `Left Alt + V`（粘贴）。
  - `Alt + Tab`、`Alt + F4`、`Ctrl + Alt + C`、`Alt + Shift + C`、`Right Alt` 等原有快捷键 **100% 原样保留**。
  - 内置 `0xE8` 掩码键防菜单闪烁机制，支持**按住 `Left Alt` 不松手连续按 `C` → `Tab`（切窗口）→ `V`（粘贴）**，不会误触软件顶部菜单栏。
- **终端智能分流（保留物理 `Ctrl + C` 中断命令）**：
  - **现代终端**（Windows Terminal、WezTerm、Alacritty、Tabby、Hyper、Warp）：自动转换为 `Ctrl + Shift + C / V`，即使未选中文本空按也**绝不会误发 `SIGINT` 杀掉运行中的进程**。
  - **传统终端**（CMD / PowerShell `conhost`、Git Bash `mintty`、PuTTY）：自动转换为 `Ctrl + Insert`（复制）/ `Shift + Insert`（粘贴）。
  - **普通软件**（浏览器、资源管理器、微信、Office、VS Code 等）：自动转换为标准 `Ctrl + C / V`。
  - 左下角物理 **`Ctrl + C`** 全程不拦截，在所有终端中依然用于发送 `SIGINT` 中断进程。

## 使用方法

1. **启动**：双击运行 `alt_cv.exe`（内置单实例锁，重复运行不会多开）。
2. **停止**：双击 `stop_alt_cv.bat`，或在终端执行：
   ```powershell
   .\alt_cv.exe --stop
   ```
3. **开机自启**：按 `Win + R` 输入 `shell:startup` 回车，将 `alt_cv.exe` 的快捷方式放入启动目录即可。
4. **管理员窗口支持**：受 Windows UIPI 安全隔离限制，若希望在「以管理员身份运行」的终端或程序中同样生效，请右键 `alt_cv.exe` → 属性 → 兼容性 → 勾选**以管理员身份运行此程序**。

## 从源码编译

需要 MinGW-w64 (`gcc`) 或 Clang：

```powershell
gcc -Wall -Wextra -Os -s -municode -mwindows alt_cv.c -o alt_cv.exe -luser32 -lkernel32
```

或直接运行 `build.bat`。

## License

MIT
