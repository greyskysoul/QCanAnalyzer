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

前往 [**Releases**](https://github.com/greyskysoul/QCanAnalyzer/releases/latest) 下载当前可用版本；历史版本见 [全部发布](https://github.com/greyskysoul/QCanAnalyzer/releases)。本分支正在准备 v2.0.0，变更与验证边界见 [v2.0.0 发布说明](doc/RELEASE_NOTES_v2.0.0.md)。

## 更新亮点 (v2.0.0)

- 🔗 **共享 CAN 连接** — 多个独立会话视图可订阅同一物理 endpoint，避免重复打开适配器。
- 📊 **DBC 监视与导航** — 增加视图级 DBC 解析状态、实时信号值、限量历史帧、信号详情及 raw 到信号的导航。
- 💾 **工作区与会话管理器** — 保存和恢复会话配置及停靠布局，并对 JSON 兼容和备份进行保护。
- 🧪 **扩展回归覆盖** — 覆盖连接、DBC、持久化、视图生命周期和压力场景。
- 完整范围与验证说明见 [v2.0.0 发布说明](doc/RELEASE_NOTES_v2.0.0.md)。

## 目录

- [下载](#下载)
- [更新亮点 (v2.0.0)](#更新亮点-v200)
- [功能特性](#功能特性)
- [v2.0.0 范围与验证](#v200-范围与验证)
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

## v2.0.0 范围与验证

本版本增加视图级 DBC 信号监视以及工作区/会话持久化，同时保留原始 CAN/CAN-FD 收发流程。此版本不包含内置 DBC 编辑器或按 DBC 信号编码发送；每个视图支持一个 active DBC。五个回归测试套件已在 Windows/MinGW 本地通过；tag 工作流会在 Windows 与 Linux 构建/测试均成功后才创建发布资产。真机高负载/驱动回显和更大真实 DBC 语料验证仍待完成。完整细节见 [v2.0.0 发布说明](doc/RELEASE_NOTES_v2.0.0.md) 与 [V2 详细设计说明](doc/PROJECT_DESIGN.md)。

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

![DBC 实时信号监视](pic/dbc_monitor.png)

![帧信号详情](pic/frame_signal_detail.png)

![会话管理器](pic/session_manager.png)

*截图使用仅调试构建包含的 MockCAN 虚拟适配器与演示数据。*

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
git clone https://github.com/Simsys/qhexedit2.git
git -C qhexedit2 checkout 5b6b9f3b64805ed3614b9d6960bc4e8209d068e7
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

QCanAnalyzer 项目源代码采用 MIT 许可证。随包提供的 `PCANBasic.dll` 为 PEAK-System 厂商组件；`ControlCAN.dll` 和 `ControlCANFD.dll` 为 ZLG 厂商组件。上述 DLL 的知识产权归各自厂商所有，不属于本项目 MIT 许可证授权范围；其使用及再分发须遵循相应厂商条款。

[MIT](LICENSE)
