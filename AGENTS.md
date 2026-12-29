# AGENTS.md

Qt/C++ 多会话 CAN / CAN-FD 总线调试分析工具。功能特性、支持设备与目录结构见 [README.md](README.md)；依赖与平台细节见 [BUILD.md](BUILD.md)；当前架构和 V2 详细设计（含待讨论项）见 [doc/PROJECT_DESIGN.md](doc/PROJECT_DESIGN.md)。

## 构建

首次构建前必须先准备 `libs/`：`libs/dbclib`（fork `greyskysoul/dbclib` 的 `qcananalyzer-v2` 分支）、`libs/qhexedit2`、`libs/Qt-Advanced-Docking-System`（固定 tag 4.5.0）都是 git submodule，先执行 `git submodule update --init --recursive`；随后拉取 LFS 资源并补齐 ADS 缺失的 `ads_version.h`：

```bash
git submodule update --init --recursive
git lfs pull
# ADS 4.5.0 的 ads_version.h 由 CMake 生成，qmake 构建下必须手工提供：
cp ci/ads_version.h libs/Qt-Advanced-Docking-System/src/ads_version.h
```

```bash
mkdir -p build && cd build
qmake "CONFIG+=release" ../QCanAnalyzer.pro
mingw32-make -j        # Windows/MinGW；Linux 用 make -j$(nproc)
```

- 产物：MinGW 在 `build/release/QCanAnalyzer.exe`，Linux/GCC 在 `build/QCanAnalyzer`。
- **只支持 MinGW/GCC**。ZCANFD/ZCAN 的 `LIBS` 是 `-lControlCANFD_win` 这类写法，而仓库内只有 MinGW 导入库（`lib*.a`），`nmake`/MSVC 链接必然失败——`BUILD.md` 中「MSVC 2019+」不可用。macOS 不在支持范围（`.pro` 只处理 `win32` 与 `unix:!macx`）。
- `CONFIG(debug, ...)` 才编译 `can/mockcanadapter.cpp`（无硬件测试用）；Release 构建**不含** MockCAN。
- CI（[.github/workflows/build.yml](.github/workflows/build.yml)）只验证 Qt 5.15.2 + MinGW/GCC，**没有 Qt6 构建**。

## 回归测试

五个独立子工程（均不在 `QCanAnalyzer.pro` 内），在 qmake 影子目录构建：

```bash
# 共享连接：同一 endpoint 只 open 一次、订阅、冲突与 TX 分发
qmake CONFIG+=release ../../tests/connection_core_test.pro && mingw32-make -j
./connection_core_test.exe

# DBC 核心：向量、四态、诊断、失败加载
qmake CONFIG+=release ../../tests/dbc_core_test.pro && mingw32-make -j
./dbc_core_test.exe

# 会话视图：DBC 列显示、原子切换、失败保留旧库、历史分批重算
qmake CONFIG+=release ../../tests/session_dbc_test.pro && mingw32-make -j
QT_QPA_PLATFORM=offscreen ./session_dbc_test.exe   # Windows 上 exe 直接在构建目录

# 持久化：工作区/SessionManager JSON、相对/绝对 DBC 路径、版本兼容与备份
qmake CONFIG+=release ../../tests/persistence_test.pro && mingw32-make -j
./persistence_test.exe

# 压力回归：6000 帧三视图、5000 行限容、共享 TX、重算裁剪与析构生命周期
qmake CONFIG+=release ../../tests/stress_regression_test.pro && mingw32-make -j
QT_QPA_PLATFORM=offscreen ./stress_regression_test.exe
```

- fixture 在 `tests/fixtures/`；测试 .pro 通过 `DBC_FIXTURE_DIR` 指向它，并把 `libs/dbclib` 源码直接编入。
- 会话视图/压力测试无需硬件，使用测试内 `FakeAdapter`；它们依赖 Qt Widgets，Windows/Linux CI 都应设 `QT_QPA_PLATFORM=offscreen`（会打印找不到字体的警告，不影响检查）。
- 当前基线（Windows Qt 5.15.2 + MinGW 8.1 Release）：`connection_core_test` 76 项、`dbc_core_test` 119 项、`session_dbc_test` 230 项、`persistence_test` 116 项、`stress_regression_test` 58 项均 0 失败。改 DBC 语义、共享连接、会话视图生命周期或持久化格式后先跑相关测试，再跑完整应用 Release 构建。

## UI 截图

界面 / 样式改动后，用仓库内的截图工具生成加载真实 `:/style.qss` 的整页截图：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/ui-screenshots/run_screenshots.ps1
```

- 默认增量构建并生成中英文 9 组界面（含关于对话框），输出到 `build/ui-screenshots/out/`；`-Locale zh_CN|en_US|all`、`-NoBuild`、`-BuildDir` 等参数见 [tools/ui-screenshots/README.md](tools/ui-screenshots/README.md)。
- 截图程序位于 `tools/ui-screenshots/`，与主程序共用 `QCanAnalyzer.pri` 的源文件 / 表单 / 资源列表，并显式编入 MockCAN；不需要硬件，也不会读写真实工作区和会话历史。
- 主程序 `QCanAnalyzer.pro` 与截图工具 `tools/ui-screenshots/ui-screenshots.pro` 都只负责各自的入口和目标配置；新增或删除共享源文件、表单、资源时同步 `QCanAnalyzer.pri`。

## 架构

```
MainWindow (QStackedWidget: 欢迎页 / CDockManager)
└── CanManager                     // 管理视图与 dock 标签组，持有 CanConnectionManager
    ├── CanConnectionManager       // endpoint -> CanConnection；唯一 open/close 所有者
    │   └── CanConnection × M      // 每个物理 endpoint 一个适配器，向 N 个订阅者广播
    │       └── CanInterface 子类：PcanAdapter / GsUsbAdapter / ZcanFdAdapter /
    │                              ZcanAdapter / SocketCanAdapter / MockCanAdapter
    └── CanSessionWidget × N       // 每个视图订阅一个 CanConnection，独立过滤/表格/发送请求
```

- `can/caninterface.h` 是唯一的抽象点，子类必须实现 `scanDevices / open / close / isOpen / sendMessage / adapterName`；可选覆写 `isAlive / availableSendChannels / setSendChannel / currentSendChannel`。
- 适配器只用两个信号上报：`messageReceived(CanMessage)` 与 `errorOccurred(QString)`。**没有异常、没有错误码约定**（仅 `sendMessage` 返回 `bool`）。
- **`CanMessage::dlc` 一律是数据字节数**，而各厂商 SDK 的 DLC 字段往往是编码值（0~15）。收包用 `canFdDlcToLen()` 归一化成字节数，发包用 `canFdLenToDlc()` 转回编码；FD 帧的字节数只能是 0~8/12/16/20/24/32/48/64。
- **波特率分仲裁域与数据域**：`open()` 的 `baud` 是仲裁域（`CanBaudRate`，值即 PCAN 编码），`dataBaud` 是数据域（`CanDataBaudRate`，值即 Hz）。`CanDataBaudRate::None` 表示经典 CAN，同时充当 CAN-FD 开关。只有 ZCANFD 与 gs_usb 会真正配置数据域；MockCAN 用它决定是否产生 FD 长帧；PCAN/ZCAN 是经典 CAN 适配器、SocketCAN 由内核按 `ip link` 配置，三者按设计忽略该参数。
- `CanSessionWidget` **不反向依赖** `CanManager`；它不再创建或打开适配器，而是绑定 `CanConnection` 并订阅 `frameReceived / frameTransmitted / errorOccurred / connectionLost`。适配器由 `CanConnection` 拥有，`CanConnectionManager` 保证同一 endpoint 只打开一次，并在参数冲突时显式拒绝。
- 视图发送必须经 `CanConnection::sendMessage()`；成功发送只产生一次共享 `frameTransmitted` 事件并广播给所有订阅视图（包括发送方），视图中不要重复插入表格。
- endpoint key 由适配器类型、通道和设备身份组成；`CanEndpointKey` / `CanConnectionParams` 定义在 `can/canendpoint.h`。最后一个订阅视图解除后才关闭并释放适配器。
- 收包全部在 GUI 线程：轮询用 `QTimer`（PCAN/ZCAN 1ms、gs_usb 2ms），只有 SocketCAN 用 `QSocketNotifier`。**没有接收线程、没有互斥锁**——不要假设存在后台线程，也不要在 GUI 线程引入阻塞调用（现存唯一例外是 `gsusbadapter.cpp` Bus-Off 恢复中的 `QThread::msleep(10)`）。
- 断线检测：`CanConnection` 用 500ms 定时器轮询 `isAlive()` 并广播给所有订阅视图。只有 gs_usb（设备时间戳）与 PCAN（`CAN_GetStatus`）真正探测硬件，ZCAN/ZCANFD/SocketCAN 是 `return m_opened`，拔线不会被发现。

## 约定

- **UI 文本必须 `tr()` 或写进 `.ui`**。代码里动态设置/会被 `retranslateUi()` 重置的文本（状态标签、`setSpecialValueText`、`setSuffix` 等），要在该 widget 的 `changeEvent(QEvent::LanguageChange)` 里重新设置——见 `CanSessionWidget::retranslateDynamicUi()`。
- **改完翻译必须重新生成 `.qm` 并提交**：`lupdate QCanAnalyzer.pro` → 编辑 `.ts` → `lrelease QCanAnalyzer.pro` → `git add -f *.qm`（`.gitignore` 忽略 `*.qm`，但两个 `.qm` 是被跟踪的，CI 只拷贝根目录产物、**从不运行 lrelease**）。`QCanAnalyzer_zh_CN.ts` 全为 `type="unfinished"`：源字符串本身即中文，界面靠回退到 source 显示，这是预期状态，不要「修好」它。
- **`.ui` 只放静态骨架**：全仓库 `.ui` 的 `<connections/>` 均为空，信号连接、动态条目、逐控件样式都在 C++ 中。不要新增 `<connections>`；槽名用 `onXxxClicked()` 风格（刻意避开 `on_<object>_<signal>` 自动连接）。
- **新增/删除共享源文件必须同步 `QCanAnalyzer.pri`**（主程序和截图工具共用）：没有 CMake、没有通配符、没有构建脚本；`QCanAnalyzer.pro` 只额外提供应用入口，`tools/ui-screenshots/ui-screenshots.pro` 额外提供截图入口与 MockCAN。
- **平台守卫**：C++ 中用 `#ifndef Q_OS_LINUX`（非 Linux 分支）/`#ifdef Q_OS_LINUX`，Debug 用 `#ifdef QT_DEBUG`，与 `.pro` 的 `win32` / `unix:!macx` / `CONFIG(debug, ...)` 块保持一致。
- 命名与风格：成员 `m_camelCase`，4 空格缩进，头文件 `#ifndef XXX_H` 保护。无 `.clang-format` / lint 配置。
- 样式分散在各 widget 的 `setStyleSheet()`，`style.qss`（编译进资源）是应用级 Material 主题：重点色为 Light Blue 600 `#039be5`（hover `#0288d1`、pressed `#0277bd`、container `#e1f5fe`、on-container `#01579b`）。`QPushButton`/`QComboBox` 的全局规则已补全背景、边框与 `::drop-down`/`::down-arrow` 子控件，不要只写其中一部分（否则 `QStyleSheetStyle` 会接管绘制并导致按钮透明、下拉箭头错位）；箭头图标在 `resources/chevron-*.svg`。按钮形态由 `ui/materialstyle.h` 的 `MaterialStyle::setButtonVariant()` 设置 `materialVariant` 属性（默认 outlined 白底描边，另有 filled/text/danger/dangerText）；`QToolButton` 只匹配显式声明该属性的控件。ADS 标签关闭按钮通过 `TabCloseButtonIsToolButton` 使用 `QToolButton`，避免套用全局 `QPushButton` 样式。改动样式后需用加载了 `:/style.qss` 的截图或真实应用验证（不加载全局样式的截图工具看不出此类问题）。
- `third_party/` 是原样引入的厂商 SDK/驱动，**不要修改**；`libs/` 下的 `dbclib`、`qhexedit2`、`Qt-Advanced-Docking-System` 都是 git submodule，分别固定到各自记录的提交，不要随意改动其版本。

## 常见陷阱

- **`CanAdapterType::MockCan` 被 `#ifdef QT_DEBUG` 包裹**：Release 下该枚举值不存在，引用处必须加同样守卫。新增适配器枚举值只能**追加在 `MockCan` 之前**；改动已有数值会破坏 `adapterType` 的整数含义。
- `CanDeviceInfo::channel` 是**复合编码**：高字节=设备索引，低字节=通道号（`(devIdx << 8) | ch`）。**例外是 PCAN**，它用 16 位硬件 handle，`CanSessionWidget` 取低 4 位。
- **ZCAN/ZCANFD 的设备扫描结果被静态缓存**：已有会话打开时 `scanDevices()` 不再真正扫描，只从缓存中剔除已占用设备（重复扫描会让在用设备发送失败）。因此「检测不到设备」通常意味着还有 ZCAN 会话没关。
- `.pro` 中关于 ZCANFD「由 `QLibrary` 动态加载」的注释与实现不符，**实际是静态 API 直接调用**（只有 PCAN 用 `QLibrary`）。以代码为准。
- 高码率收包路径是明确的性能风险点：适配器逐帧 `emit`，`onMessageReceived` 同步 `insertRow`，表格上限 5000 行，通道使能与软过滤都是逐条线性扫描，**没有批量/节流刷新**。优化前先定位真实瓶颈（另见文末「已知设计问题」）。
- 文档与实现曾多处不一致，已在 2026-09 校正 `README.md` / `BUILD.md`；若再发现偏差，**以代码和 `.pro` 为准**。
- **`libs/dbclib/include/dbc/signalgroup.h` 的形参名叫 `signals`**，与 Qt 的 `signals` 宏冲突。把 dbclib 头包含在 Qt 头之后时，须先 `#undef signals`（见 `dbc/dbcdatabase.cpp`）；不要把它引入公共 Qt 头文件。DBC 上下文中的 `tr()` 用 `DbcDatabase::tr()`（`Q_DECLARE_TR_FUNCTIONS`）。

## 新增一个 CAN 适配器

六个注册点，缺一不可：

1. `can/<name>adapter.h/.cpp` — 继承 `CanInterface`，实现 6 个纯虚函数；`open(channel, baud, dataBaud)` 中 `dataBaud == CanDataBaudRate::None` 表示经典 CAN。`scanDevices()` 填 `CanDeviceInfo` 时按复合编码写 `channel`。
2. `can/caninterface.h` — 在 `CanAdapterType` 追加枚举值（`MockCan` 之前）。
3. `QCanAnalyzer.pri` — 加入 `SOURCES`/`HEADERS`（主程序和截图工具共用）；平台专属代码放进对应的 `win32` / `unix:!macx` 块。
4. `ui/sessionconfigdialog.cpp` — 适配器下拉框 `addItem()`（显示名与 `CanAdapterType`）。
5. `can/canmanager.cpp` — `createAdapter()` 工厂 switch（共享连接创建适配器）、`scanDevices()` switch（按类型创建栈上临时适配器扫描）和 `supportedAdapterTypes()`。
6. `can/canmanager.cpp` — `defaultDeviceName()` 的 switch（默认标题/设备身份；`xxxAdapter::channelName(channel)`）。

## 热点文件

| 文件 | 为什么重要 |
| --- | --- |
| `ui/cansessionwidget.cpp` | 功能主体：收发、报文表格、软过滤、周期/批量发送、CSV 导出、DBC 实时信号监视、历史消息列表与 raw→DBC 导航 |
| `ui/framesignaldialog.cpp` | 单帧信号详情窗口：成功解码信号、物理值/单位/枚举/原始值/位定义、可展开 CAN 原始信息；双击信号触发导航 |
| `can/caninterface.h` | 适配器抽象基类、`CanAdapterType`/`CanBaudRate` 枚举、波特率字符串互转 |
| `can/canmessage.h` | `CanMessage` 与 `canFdDlcToLen` / `canFdLenToDlc`（DLC 编解码互转） |
| `can/canmanager.cpp` | 视图 / dock 标签组生命周期、共享连接获取/释放、创建视图和默认标题 |
| `can/canconnection.h` / `can/canconnectionmanager.h` | 共享连接所有权、订阅、健康检查、endpoint 复用与参数冲突处理 |
| `dbc/dbcdatabase.h/.cpp` | DBC 加载、自建 ID+帧格式索引、位提取、mux、四态与诊断；不依赖库内解码状态 |
| `persistence/persistenceutil.h/.cpp` | 视图 JSON 编解码、schema 头校验、备份命名与读写工具 |
| `persistence/workspacefile.h/.cpp` / `persistence/sessionmanager.h/.cpp` | 工作区 JSON（相对/绝对 DBC 路径、dock 布局）与会话历史 JSON（记录、兼容备份恢复） |
| `ui/persistencecontroller.cpp` | 工作区/历史恢复流程：endpoint 预检替换、DBC 重定位、视图恢复与布局恢复 |
| `ui/sessionmanagerdialog.cpp` / `ui/endpointresolutiondialog.cpp` | 会话管理器与 endpoint 替换选择对话框（代码构建 UI） |
| `mainwindow.cpp` | 文件菜单工作区/会话管理入口、SessionManager 自动记录与启动兼容处理 |
| `ui/sessionconfigdialog.cpp` | 新建会话对话框；适配器下拉框与 `CanManager::scanDevices()` 调用 |
| `main.cpp` | 高 DPI、Fusion 主题、`--lang` 参数、加载全局 qss |

## 已知设计问题（待修）

- **SocketCAN 的 `msg.channel` 恒为 0**：`scanDevices()` 把接口下标写进 `CanDeviceInfo::channel`，但回包统一标 0，多接口会话无法区分来源。

## V2 实现进度与已确认设计

> 共享连接核心、会话视图绑定、创建视图复用已有连接与独立标题、DBC 生命周期与 raw 四态、DBC 实时信号监视/历史消息/raw→DBC 导航、工作区与 SessionManager 持久化、阶段 6 自动化压力/回归均已实现（Windows/MinGW 本地回归通过；GitHub tag 工作流要求 Windows/Linux 构建和回归全部通过后才创建发布）；其余未标注条目仍是设计基线，不得写成当前已实现能力。真机高负载和更大真实 DBC 语料仍待专项验证。完整需求、架构、验收标准和待讨论事项见 [doc/PROJECT_DESIGN.md](doc/PROJECT_DESIGN.md)。

- **不内置 DBC 编辑器**；提供 DBC 文件解析和实时信号监视。解析库为 git submodule [`greyskysoul/dbclib`](https://github.com/greyskysoul/dbclib) 的 `qcananalyzer-v2` 分支（固定提交 `c255613`）；应用层 `dbc/dbcdatabase` 已实现加载/索引/校验/位提取/四态；发布前以 v2.0.0 tag 对应的 Windows/Linux CI 结果为准。
- **DBC 生命周期（已实现）**：新建会话时可选 DBC；视图内 DBC 页可选择/替换/重新加载/卸载；未加载时只显示文件选择区与引导，加载失败保留旧库（首次失败不激活，可重试）。
- **DBC 实时信号监视（已实现，阶段 5）**：DBC 页按 message → signal 树展示所有定义信号（报文分组默认折叠），支持按报文 ID、报文名、信号名搜索；显示物理值/单位/原始值/枚举/最近更新时间和 `未收到`/`实时`/`陈旧`（2 秒未更新）状态。监视状态由 100ms 定时器批量刷新 dirty 行，不给每帧全量刷新。加载/切换/卸载 DBC 会重置监视值，历史行重算不回填实时值。
- **历史消息列表（已实现）**：DBC 页底部历史表与视图 raw 表同源（同一 `m_rowRecords`，上限 5000，最新在底部），每条被该视图过滤器接受的 RX/TX 帧一行；切换 DBC 时按批次同步重算解析状态。
- **帧信号详情与导航（已实现）**：双击 raw 帧或历史消息打开非模态 `FrameSignalDialog`（`ui/framesignaldialog.cpp`），只列出成功解出的信号，含物理值/单位/枚举/原始值/位定义，CAN 帧原始信息在默认折叠的可展开区域；双击详情信号会清空信号搜索、切到 DBC 页、展开分组并定位/短暂高亮目标信号。`?`/`×` 帧没有可导航信号，`!` 帧只能导航实际解出的信号。
- **工作区持久化（已实现）**：文件菜单提供打开/保存/另存工作区；JSON（`QCanAnalyzer.Workspace`，schemaVersion 1）保存各视图 `SessionViewConfig`（endpoint/连接参数、标题、过滤、通道使能、autoScroll、DBC 分栏尺寸）与 ADS `dockStateXml`；不保存 raw 历史或实时信号值。工作区内 DBC 保存相对路径，外部保存绝对路径；视图以稳定 `viewId` 映射 dock objectName（`sessionDock-<viewId>`）恢复布局。
- **SessionManager（已实现）**：应用配置目录下独立 `session-manager.json`（`QCanAnalyzer.SessionManager`，schemaVersion 1），自动记录新建/恢复的会话配置并在视图关闭时更新；文件菜单“会话管理器…”支持新建会话、打开记录（复用运行中同 id 视图或按配置恢复）与删除记录。DBC 路径始终绝对。
- **版本/备份策略（已实现）**：两类 JSON 写 `schemaVersion`/`createdByVersion`；遇到无法转换或由更新版本创建的文件不修改原文件，只搜索本应用生成且可加载的备份并提示选择；拒绝使用备份后询问是否先备份再新建（选择否即本次运行禁用写入）。保存工作区覆盖无法转换的旧文件前也会先备份。备份名为 `<原文件名>.backup-v<版本>-<yyyyMMdd-HHmmss>[-N].json`，仅可用 `Persistence::isBackupFileName()` 识别的文件名参与搜索。当前只有 schemaVersion 1，迁移函数按版本预留。
- **恢复交互（已实现）**：打开工作区前按引用适配器扫描 endpoint（不可用时补扫其他支持的适配器并纳入运行中的共享连接），不可用项用 `EndpointResolutionDialog` 逐项选择替换或跳过；缺失 DBC 提示重定位或跳过该 DBC；创建失败的视图收集错误后统一提示。`ui/persistencecontroller.cpp` 负责上述流程，`EndpointResolutionDialog`/`SessionManagerDialog` 为代码构建 UI。
- 生效 DBC 时，raw 帧表显示四态结果：`?` 无匹配报文定义、`✓` 完整成功、`×` 结构解码失败、`!` 部分解析/警告（已实现，含 tooltip/颜色/可访问文本、隐藏列与分批重算）。匹配键包括 CAN ID 与标准/扩展格式。未知枚举值、超出物理范围和 checksum/CRC 不应误报为结构解码失败；DBC 通常不定义任意校验算法。
- **目标会话是视图，不再拥有底层适配器（已实现）**：一个物理接口/通道由共享连接对象只打开一次，多个会话视图订阅同一帧流；过滤器、DBC、raw 表和信号状态仍是每个视图独立的。
- 关闭单个视图只解除订阅；最后一个视图关闭时才关闭接口（已实现）。物理连接参数（波特率、CAN-FD 等）由共享连接统一持有，不得被某个视图静默改写。
- 阶段 6 压力回归（已实现测试，Windows/MinGW 通过）：6000 帧三视图、5000 行 raw/history 限容、视图独立过滤、共享 TX 唯一事件且不按 ID/payload/时间猜测丢弃 RX、DBC 重算与历史裁剪并发、最后一个视图直接析构的生命周期。视图析构前必须先断开共享连接信号，避免连接关闭回调重入正在销毁的控件。
- 新建视图可设置独立的 dock 标签标题；默认标题应可区分同一设备上的多个视图（已实现）。
- 多视图 RX/TX 分发须避免重复打开设备和重复显示发送回显；实时解码/UI 刷新应批量或限频，不能简单复制每帧 `QTableWidget::insertRow()` 到所有视图。

共享连接所有权和订阅生命周期已经抽离；后续不要在视图中重新引入 adapter 的 `open()/close()` 或重复创建适配器。DBC 生命周期、诊断、raw 四态、实时信号监视/历史消息/raw→DBC 导航、工作区与 SessionManager 持久化、阶段 6 自动化压力回归已实现，不要重复实现或绕开 `DbcDatabase`/`Persistence` 层；后续主要是每个发布 tag 的双平台 CI 门禁、真机高吞吐/驱动回显验证和更大真实 DBC 语料回归。
