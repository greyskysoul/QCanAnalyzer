# QCanAnalyzer — CAN / CAN-FD 总线调试分析工具

[English](README.md) | 简体中文

[![release](https://img.shields.io/github/v/release/greyskysoul/QCanAnalyzer?color=3498db)](https://github.com/greyskysoul/QCanAnalyzer/releases)
[![downloads](https://img.shields.io/github/downloads/greyskysoul/QCanAnalyzer/total?color=2ecc71&label=downloads)](https://github.com/greyskysoul/QCanAnalyzer/releases)
[![build](https://github.com/greyskysoul/QCanAnalyzer/actions/workflows/build.yml/badge.svg)](https://github.com/greyskysoul/QCanAnalyzer/actions/workflows/build.yml)
[![platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-lightgrey.svg)](https://github.com/greyskysoul/QCanAnalyzer)
[![language](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://github.com/greyskysoul/QCanAnalyzer)
[![framework](https://img.shields.io/badge/Qt-5.15%2B-blue.svg)](https://www.qt.io)
[![license](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

> 基于 Qt + qt-advanced-docking-system 的跨平台 CAN / CAN-FD 总线调试分析工具。
> 支持 **PCAN、gs_usb (candleLight)、ZCANFD (ZLG USBCANFD)、ZCAN (ZLG USBCAN)、SocketCAN**。
> 仅支持 Windows / Linux（MinGW 或 GCC）。

> ⚠️ **AI 声明**: 本项目 100% 由 GitHub Copilot (DeepSeek V4.1 Flash) 在 VS Code 中生成，包括但不限于：工程结构设计、多适配器架构、Qt Advanced Docking System 集成、所有 UI 布局与样式、CAN 报文收发逻辑。人工仅负责提出需求和编译验证。

---

## 下载

| 平台 | 文件 | 说明 |
| ---- | ---- | ---- |
| Windows x64 | `QCanAnalyzer-windows-x64.zip` | 免安装，解压后运行 `QCanAnalyzer.exe` |
| Linux x86_64 | `QCanAnalyzer-*.AppImage` | `chmod +x` 后直接运行 |

前往 [**Releases**](https://github.com/greyskysoul/QCanAnalyzer/releases/latest) 下载最新版 **v1.1.0**；历史版本见 [全部发布](https://github.com/greyskysoul/QCanAnalyzer/releases)。

## 更新亮点 (v1.1.0)

- 📡 **CAN-FD 数据域波特率真正生效** — `CanInterface::open()` 新增数据域参数并在创建会话时正确下发，仲裁域 / 数据域可分别配置
- 🔢 **统一 CAN-FD DLC 语义** — `CanMessage::dlc` 全链路统一为数据字节数，修正长帧显示
- 🧹 **清理编译警告与死代码**，精简注释
- 📸 **文档更新** — 更新了当前界面截图

## 目录

- [下载](#下载)
- [更新亮点 (v1.1.0)](#更新亮点-v110)
- [功能特性](#功能特性)
- [V2 设计方向（规划中）](#v2-设计方向规划中)
- [支持的设备](#支持的设备)
- [截图](#截图)
- [快速开始](#快速开始)
- [构建](#构建)
- [项目结构](#项目结构)
- [扩展其他 CAN 设备](#扩展其他-can-设备)
- [许可证](#许可证)

## 功能特性

- 🔌 **多设备支持** — PCAN (PEAK USB/PCI)、gs_usb (candleLight)、ZCANFD/ZCAN (ZLG USBCANFD)、SocketCAN (Linux)
- 🐧 **跨平台** — Windows + Linux，Linux 下原生支持 SocketCAN，自动隐藏不可用适配器
- 🪟 **多会话停靠** — 基于 Qt Advanced Docking System，同时开启多个 CAN 会话，标签页分组、自由拖拽布局
- 📡 **CAN-FD 支持** — DLC 0~64，数据输入框支持 64 字节十六进制数据；仲裁域与数据域波特率可分别设置
- 📥 **灵活发送** — 标准帧/扩展帧/远程帧；周期发送（锁定周期防误触）；指定帧数批量发送；发送中可随时打断
- 🔢 **十六进制输入** — 数据输入自动过滤非法字符，仅保留 0-9、A-F、空格
- 🔍 **软过滤器** — ID 掩码过滤 + 通道使能复选框，可灵活筛选关注的报文
- 📊 **通道识别** — 报文列表显示通道列，多通道设备可区分来源
- 💾 **CSV 导出** — 一键保存所有收发帧为 CSV（含通道信息）
- 🔗 **断线检测** — 500ms 间隔监控设备连接，gs_usb 支持自动通道恢复；ZCANFD 防重复打开保护
- 🌍 **多语言** — 内置简体中文 / English 翻译系统
- 🎨 **高 DPI 适配** — 175% 缩放正常

## V2 开发进展（进行中）

当前工作区已开始 V2 实现（不属于 v1.1.0 发布内容）：

- 多个独立会话视图共享同一个物理 CAN 连接；每个视图各自维护过滤器、DBC 状态、raw 表和标签标题，底层硬件只打开一次。
- 新建会话或 DBC Tab 中可按视图可选加载 DBC（选择、替换、重新加载、卸载），并提供文件级诊断。
- raw 帧表增加四态 DBC 解析列，带 tooltip、可访问文本和已有历史行的分批重算；未知枚举值和物理范围告警不会被误报为结构解码失败。
- DBC 实时信号监视页按 message → signal 分组，可按报文 ID、报文名、信号名搜索；显示物理值、单位、原始值/枚举和最近更新时间。从未收到的信号显示“未收到”，收到后连续 2 秒未更新标记为“陈旧”。
- 每个视图保留最近 5000 条历史消息列表（最新在底部）；双击 raw 帧或历史消息打开帧信号详情，展示成功解出的信号、枚举文本、原始值和位定义，CAN 帧原始信息位于可展开区域。
- raw→DBC 两步导航：先双击 raw 帧或历史消息打开帧信号详情，再双击某个信号切换到 DBC Tab 并定位/高亮对应的实时监视项。`?` 无匹配和 `×` 结构解码失败的帧没有可导航信号，`!` 部分解析帧只提供实际成功解出的信号。
- 工作区持久化（文件 → 打开/保存/另存工作区）：JSON 保存每个视图的 endpoint/连接参数、标题、过滤设置、DBC 路径、信号/历史分栏尺寸以及 ADS dock 布局，不保存 raw 历史消息或实时信号值。工作区目录内的 DBC 保存为相对路径，目录外的保存为绝对路径。打开工作区前预检全部 endpoint，可对不可用项选择替换或跳过对应会话，并在 DBC 文件缺失时提示重新定位。工作区与会话历史 JSON 均记录 `schemaVersion` 和 `createdByVersion`；无法转换的文件不会被静默覆盖，会搜索同目录下的应用生成兼容备份并提示选择，重建前先备份原文件。
- 会话管理器（文件 → 会话管理器…）：在应用配置目录独立维护 `session-manager.json`，保存历史打开过的会话配置（DBC 路径为绝对路径），支持新建会话、打开历史记录和删除记录；会话创建与关闭时自动更新记录。

阶段 6 的自动化压力/回归验证已补齐，并在 Windows/MinGW 本地通过；仍在进行：Linux/GCC CI 实跑、真机高频负载与驱动回显验证。

完整的当前架构、状态定义、未决事项、实施阶段与验收标准见 [V2 详细设计说明](doc/PROJECT_DESIGN.md)。

## 支持的设备

| 适配器        | 平台            | 说明                                            |
| ------------- | --------------- | ----------------------------------------------- |
| **PCAN**      | Windows         | PEAK-System 全系列，需 PCANBasic.dll            |
| **gs_usb**    | Windows / Linux | candleLight 等开源 CAN 适配器                   |
| **ZCANFD**    | Windows / Linux | ZLG USBCANFD 系列 (CAN FD)，需 ControlCANFD.dll |
| **ZCAN**      | Windows         | ZLG USBCAN 系列 (仅标准 CAN)，需 ControlCAN.dll |
| **SocketCAN** | Linux           | 内核原生 CAN 子系统 (can0, vcan0...)            |

### Linux 下 SocketCAN 使用注意

SocketCAN **不支持软件设置波特率**，请在连接前用 `ip` 命令配置：

```bash
sudo ip link set can0 type can bitrate 500000
sudo ip link set up can0
# 虚拟 CAN 用于测试:
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0
```

## 截图

| 欢迎页 | 新建会话 |
| ------ | -------- |
| ![欢迎页](pic/welcome.png) | ![新建会话](pic/session_config.png) |

| CAN 会话 | CAN-FD 会话 |
| ------------------ | ----------- |
| ![CAN 会话](pic/session.png) | ![CAN-FD 会话](pic/session_fd.png) |

![数据发送](pic/data_send.png)

## 快速开始

1. 从 [下载](#下载) 或 [Releases](https://github.com/greyskysoul/QCanAnalyzer/releases/latest) 获取对应平台的包并解压
2. 运行 `QCanAnalyzer` (Linux) 或 `QCanAnalyzer.exe` (Windows)
3. 在欢迎页点击 **新建会话**，选择设备 / 通道 / 波特率，即可开始收发

## 构建

详细步骤见 [BUILD.md](BUILD.md)，简要流程如下：

### 环境要求

- **Qt 5.15+** (推荐 MinGW 64-bit / GCC)
- **Windows** 或 **Linux**
- Git + Git LFS

### 步骤

```bash
# 1. 初始化 dbclib submodule (fork 分支 qcananalyzer-v2)
git submodule update --init --recursive

# 2. 克隆其余依赖库 (libs/ 不入库，必须手动准备)
mkdir -p libs && cd libs
git clone --depth 1 --branch 4.5.0 https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System.git
git clone --depth 1 https://github.com/Simsys/qhexedit2.git
# 国内镜像: git clone https://gitee.com/czyt1988/Qt-Advanced-Docking-System.git
cd ..
```

```bash
# 3. 拉取 LFS 资源，并补齐 ADS 缺失的版本头文件 (qmake 构建必需)
git lfs pull
cp ci/ads_version.h libs/Qt-Advanced-Docking-System/src/ads_version.h
```

**所有设备的 DLL / .a 文件已通过 Git LFS 存放在 `third_party/` 下**，克隆后请确保 LFS 文件已拉取：

```bash
git lfs pull
```

**Windows — PCAN 设备**:

```bash
# PCANBasic.dll 已通过 Git LFS 存放在 third_party/pcan/ 目录
# 仍需安装 PEAK 驱动: https://www.peak-system.com
```

**Windows — gs_usb 设备**:

```bash
# gs_usb (candleLight) 使用 candle API 静态编译，无需外部 DLL
# 需要安装 WinUSB 驱动 (使用 Zadig 工具: https://zadig.akeo.ie/)
```

**Windows — ZCANFD / ZCAN 设备**:

```bash
# ControlCANFD.dll / ControlCAN.dll 已通过 Git LFS 存放在 third_party/zcanfd/ 和 third_party/zcan/
# 需要安装 ZLG USBCAN 驱动 (随设备提供)
```

**Linux — ZCANFD 设备**:

```bash
# libcontrolcanfd.a 已通过 Git LFS 存放在 third_party/zcanfd/
# 静态链接，无需额外运行时依赖
```

**Linux**:

```bash
# Linux 下 gs_usb 和 SocketCAN 均通过内核驱动，无需额外 DLL
# 确保加载了对应内核模块:
sudo modprobe gs_usb        # candleLight 设备
sudo modprobe can; sudo modprobe can_raw  # SocketCAN
```

```bash
# 3. 构建 (详见 BUILD.md)
mkdir -p build && cd build
qmake "CONFIG+=release" ../QCanAnalyzer.pro
make -j$(nproc)   # Linux
mingw32-make -j   # Windows MinGW
```

> 也可以直接使用仓库内的 GitHub Actions 工作流在云端自动构建（见 [.github/workflows/build.yml](.github/workflows/build.yml)）。

## 项目结构

```plaintext
QCanAnalyzer/
├── doc/PROJECT_DESIGN.md       # 当前架构与 V2 设计/进度
├── QCanAnalyzer.pro           # Qt 工程
├── main.cpp                   # 入口 (高DPI + Fusion风格 + 图标)
├── mainwindow.h/.cpp/.ui      # 主窗口 (StackedWidget: 欢迎页 ↔ Dock区域)
├── resources.qrc              # Qt 资源文件
├── icon.png / icon.ico        # 程序图标
├── can/
│   ├── canmessage.h           # CanMessage 数据结构 (CAN-FD 64字节)
│   ├── caninterface.h         # CanInterface 抽象基类 + 波特率工具
│   ├── canmanager.h/.cpp      # 多会话管理器 (标签组管理)
│   ├── pcanadapter.h/.cpp     # PCAN 适配器 (动态加载 PCANBasic.dll)
│   ├── gsusbadapter.h/.cpp    # gs_usb 适配器 (candleLight, bittiming 自动搜索)
│   ├── zcanfdadapter.h/.cpp   # ZCANFD 适配器 (ZLG USBCANFD, CAN FD)
│   ├── zcanadapter.h/.cpp     # ZCAN 适配器 (ZLG USBCAN, 仅标准 CAN)
│   ├── socketcanadapter.h/.cpp # SocketCAN 适配器 (Linux, QSocketNotifier)
├── third_party/
│   ├── CandleApiDriver/       # candle API (编译进可执行文件)
│   ├── pcan/PCANBasic.dll     # PCAN Basic API (Git LFS)
│   ├── zcanfd/                # ZCANFD SDK (Git LFS)
│   └── zcan/                  # ZCAN (VCI) SDK (Git LFS)
├── ui/
│   ├── welcomewidget.h/.cpp/.ui        # 欢迎页
│   ├── sessionconfigdialog.h/.cpp/.ui   # 新建会话对话框 (设备/通道/波特率/CAN-FD)
│   └── cansessionwidget.h/.cpp/.ui     # CAN 会话面板 (收发/表格/软过滤/CSV导出)
├── pic/                       # 截图
└── libs/
    ├── Qt-Advanced-Docking-System/  # 停靠框架 (需自行克隆)
    ├── qhexedit2/                   # 十六进制编辑器 (需自行克隆)
    └── dbclib/                      # DBC 解析库 (git submodule，fork 分支 qcananalyzer-v2)
```

## 扩展其他 CAN 设备

继承 `CanInterface` 并实现纯虚函数即可接入新设备：

```cpp
class MyAdapter : public CanInterface {
    Q_OBJECT
public:
    QList<CanDeviceInfo> scanDevices() override;
    bool open(int channel, CanBaudRate baud,
              CanDataBaudRate dataBaud = CanDataBaudRate::None) override;
    void close() override;
    bool isOpen() const override;
    bool sendMessage(const CanMessage &msg) override;
    QString adapterName() const override { return "MyDevice"; }
};
```

然后在 `CanSessionWidget` 中注册该适配器即可。完整接入需要改动 **6 处**（新增适配器文件、`CanAdapterType` 枚举、`.pro` 源文件列表、`SessionConfigDialog` 下拉框与扫描分支、`CanSessionWidget` 成员与 `connectDevice()` 分支、`CanManager` 标签名分支），清单见 [AGENTS.md](AGENTS.md)。

## 许可证

[MIT](LICENSE)
