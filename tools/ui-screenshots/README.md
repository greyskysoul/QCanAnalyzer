# UI 截图工具

一个独立的 Qt Widgets 可执行程序，用真实的主窗口、对话框和会话视图生成整页截图，方便每次 UI / 样式调整后快速检查外观。

它和主程序共用 [QCanAnalyzer.pri](../../QCanAnalyzer.pri) 中的源文件、表单、资源与样式，并加载真实的 `:/style.qss`。截图时使用仅调试构建才有的 `MockCAN` 虚拟适配器喂入演示帧，不需要 CAN 硬件；运行过程中不会读取或写入你本机的真实工作区和会话历史。

## 快速开始（Windows / PowerShell）

准备依赖（见 [BUILD.md](../../BUILD.md)），并确保 `qmake`、`mingw32-make` 在 `PATH` 中，或通过参数指定路径：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/ui-screenshots/run_screenshots.ps1
```

默认会增量构建截图程序，然后依次生成中文和英文截图，输出到：

```text
build/ui-screenshots/out/
```

常用参数：

```powershell
# 只生成中文 / 只生成英文
powershell -NoProfile -ExecutionPolicy Bypass -File tools/ui-screenshots/run_screenshots.ps1 -Locale zh_CN
powershell -NoProfile -ExecutionPolicy Bypass -File tools/ui-screenshots/run_screenshots.ps1 -Locale en_US

# 指定构建目录、Qt 工具路径
powershell -NoProfile -ExecutionPolicy Bypass -File tools/ui-screenshots/run_screenshots.ps1 `
  -BuildDir build/ui-screenshots `
  -Qmake C:\Qt\5.15.2\mingw81_64\bin\qmake.exe `
  -Make C:\Qt\Tools\mingw810_64\bin\mingw32-make.exe

# 已经构建过，只重新截图
powershell -NoProfile -ExecutionPolicy Bypass -File tools/ui-screenshots/run_screenshots.ps1 -NoBuild
```

如果 PowerShell 执行策略允许直接运行脚本，也可以：

```powershell
.\tools\ui-screenshots\run_screenshots.ps1
```

Windows 下手动运行 `ui-screenshots.exe` 前，需要把 Qt 的 `bin`、MinGW 的 `bin` 以及 `third_party/zcan`、`third_party/zcanfd`、`third_party/pcan` 加入 `PATH`（程序虽然只使用 MockCAN，但仍会加载厂商适配器导入库）；上面的脚本会自动处理这些路径。如果没有拉取 Git LFS 中的厂商 DLL，运行会因缺少 `ControlCAN.dll` / `ControlCANFD.dll` 而启动失败。

## 手动构建（Windows / Linux）

```bash
mkdir -p build/ui-screenshots
cd build/ui-screenshots
qmake ../../tools/ui-screenshots/ui-screenshots.pro "CONFIG+=release"
make -j$(nproc)        # Linux；Windows/MinGW 用 mingw32-make -j4
./ui-screenshots       # 默认 zh_CN；Windows 为 .\ui-screenshots.exe
```

截图程序接收一个可选的语言参数：`zh_CN` 或 `en_US`。输出目录默认是仓库根目录下的 `build/ui-screenshots/out/`；也可以通过环境变量 `UI_SCREENSHOT_OUT_DIR` 覆盖。

## 输出文件

每个语言会生成 9 张 PNG，文件名后缀 `_zh` / `_en`：

| 文件名 | 内容 |
| --- | --- |
| `welcome_*.png` | 欢迎页 |
| `about_*.png` | 关于对话框（含第三方库与 DLL 著作权只读文本） |
| `session_config_*.png` | 新建 CAN 会话对话框（已选择 MockCAN 并扫描设备） |
| `session_*.png` | 会话窗口 - 报文页（发送/接收演示帧、已加载 DBC） |
| `dbc_tab_*.png` | 会话窗口 - DBC 页（展开信号树） |
| `data_send_*.png` | 会话窗口 - 批量发送中状态 |
| `frame_signal_detail_*.png` | 帧信号详情对话框 |
| `session_fd_*.png` | CAN-FD 会话窗口 |
| `session_manager_*.png` | 会话管理器（含两条演示记录） |

## 维护说明

- **新增 UI 源文件 / 表单 / 资源**：只改 [QCanAnalyzer.pri](../../QCanAnalyzer.pri)，主程序和截图工具都会自动编译进去，不需要同步两份文件列表。
- **新增要截图的界面或状态**：在 [main.cpp](main.cpp) 中搭建该控件/交互后调用 `saveWidget()` 或 `captureWindow()`；演示 DBC 在 [demo.dbc](demo.dbc)。
- 截图程序使用 release 优化构建，但显式定义了 `QT_DEBUG` 并编入 `can/mockcanadapter.cpp`，因此无需切换到 Debug 构建。
- 输出在 `build/ui-screenshots/out/`（已被 `.gitignore` 忽略）。仓库中的 [pic/](../../pic) 文档截图不会自动替换；需要更新 README 截图时，自行挑选并拷贝对应 PNG。
- [run_screenshots.ps1](run_screenshots.ps1) 未做代码签名，推荐按上面的 `-ExecutionPolicy Bypass` 方式调用。
