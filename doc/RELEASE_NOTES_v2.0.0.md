# QCanAnalyzer v2.0.0 发布说明 / Release Notes

## 简体中文

### 概览

v2.0.0 是一次以多会话共享连接、DBC 解码与监视、工作区持久化为核心的功能更新。原有 CAN / CAN-FD 报文收发、适配器支持、过滤和 CSV 导出流程继续保留。

### 新增与改进

- **共享物理连接与独立会话视图**：同一设备 endpoint 可由多个视图共享，底层适配器只打开一次；每个视图有独立标题、过滤器、报文表和 DBC 状态。连接参数冲突会显式拒绝，关闭最后一个视图时才释放连接。
- **DBC 文件加载与诊断**：新建会话时可选加载 DBC，之后也可在 DBC 页选择、替换、重新加载或卸载。加载失败不会破坏已有有效 DBC；首次加载失败仍可创建 raw 会话并稍后重试。
- **raw 帧 DBC 四态**：`?` 表示无匹配定义，`✓` 表示成功解码，`×` 表示结构解码失败，`!` 表示部分解析或存在警告。状态附有提示信息，替换 DBC 后会分批重算已有历史行。
- **实时信号监视与帧详情导航**：按报文和信号组织并搜索信号；显示物理值、单位、原始值/枚举及更新时间。未收到的信号明确标记，连续 2 秒未更新时标记为陈旧。每个视图最多保留 5000 条历史帧；双击帧可查看历史解码详情，并可从成功解析的信号跳转至 DBC 监视项。
- **工作区保存与恢复**：工作区 JSON 保存视图配置、DBC 路径和停靠布局，不保存 raw 历史或实时值。恢复时可处理不可用 endpoint 的替换/跳过，并重新定位缺失 DBC 文件。
- **会话管理器与配置保护**：自动维护历史会话配置，支持新建、打开和删除记录。工作区与会话历史包含 schema/version 信息；遇到不兼容文件时不会静默覆盖，并提供备份查找及重建前备份流程。
- **界面和稳定性**：更新欢迎页和 DBC 状态图标；修复最后一个视图析构期间连接关闭回调重入导致的崩溃。

### 验证情况

仓库记录的 Windows Qt 5.15.2 + MinGW 8.1 Release 本地回归基线为 5 个套件、共 599 项检查且 0 失败：连接核心 76、DBC 核心 119、会话 DBC 230、持久化 116、压力回归 58。压力测试覆盖三视图 6000 帧、每视图 5000 行限容、共享 TX 分发、DBC 重算与视图生命周期；该合成压力场景不代表真实硬件总线吞吐能力。

### 已知范围与发布前验证项

- GitHub Release 工作流要求 Windows 与 Linux 构建/测试 job 均成功后才创建发布并上传资产；发布时应以 v2.0.0 tag 对应的 Actions 结果为准。
- 真机高负载、各厂商驱动回显行为及更大规模真实 DBC 语料尚未完成专项验证；DBC 不承诺兼容所有扩展语法，也不负责 CRC/校验和验证。
- 本版本不含内置 DBC 编辑器、按 DBC 信号编码发送或多 DBC 合并；每个视图仅支持一个 active DBC。
- 已知 SocketCAN 限制：接收帧的 channel 当前恒为 0，多接口场景无法据此区分来源。
- Windows 包中的 `PCANBasic.dll` 著作权为 © 2026 PEAK-System Technik GmbH；`ControlCAN.dll` 与 `ControlCANFD.dll` 的著作权为 © 珠海创芯科技有限公司，知识产权归各自厂商所有，不属于项目 MIT 许可证授权范围。
- 构建目标为 Windows/MinGW 与 Linux/GCC；不支持 MSVC 和 macOS。适配器的驱动、断线探测能力和所需运行库因设备而异，请参阅 README 与 BUILD 文档。

## English

### Overview

v2.0.0 is a feature release centered on shared multi-session connections, DBC decoding and monitoring, and workspace persistence. The existing CAN/CAN-FD transmit/receive workflow, adapter support, filtering, and CSV export remain available.

### Added and improved

- **Shared physical connections with independent views**: multiple views can share one device endpoint while opening the underlying adapter only once. Each view keeps its own title, filters, frame table, and DBC state. Conflicting connection parameters are rejected explicitly; the connection closes when its last view is detached.
- **DBC loading and diagnostics**: load a DBC when creating a session or choose, replace, reload, or unload it from the DBC tab. A failed replacement preserves the active DBC; a failed initial load does not prevent creating a raw CAN session.
- **Four-state DBC status for raw frames**: `?` means no matching definition, `✓` means successful decoding, `×` means a structural decode failure, and `!` means partial decoding or a warning. Tooltips explain the result, and existing rows are recomputed in batches after a DBC change.
- **Live signal monitoring and frame-detail navigation**: search signals by message ID, message name, or signal name; inspect physical values, units, raw values/enums, and update times. Never-received signals are labeled explicitly, and signals become stale after two seconds without an update. Each view retains up to 5,000 history frames; frame details can navigate from successfully decoded signals to their monitor entries.
- **Workspace save and restore**: workspace JSON stores view configuration, DBC paths, and dock layout, but not raw history or live signal values. Restore flow supports replacing/skipping unavailable endpoints and relocating missing DBC files.
- **Session Manager and configuration safeguards**: historical session configurations can be created, reopened, and deleted. Workspace and session-history files include schema/version metadata; incompatible files are not silently overwritten and backup/rebuild paths are provided.
- **UI and stability**: refreshed the welcome page and DBC status icons; fixed a crash caused by a connection-close callback re-entering a view during destruction.

### Validation

The repository records a Windows Qt 5.15.2 + MinGW 8.1 Release local baseline of five suites, 599 checks total, and zero failures: connection core 76, DBC core 119, session DBC 230, persistence 116, and stress regression 58. Stress coverage includes 6,000 frames across three views, the 5,000-row per-view cap, shared TX distribution, DBC recomputation, and view lifetime. This synthetic stress scenario is not a real-hardware bus-throughput measurement.

### Known scope and pre-release validation

- The GitHub Release workflow creates the release and uploads assets only after both Windows and Linux build/test jobs succeed; check the Actions result for the v2.0.0 tag.
- High-load tests on physical adapters, vendor-driver echo behavior, and broader real-world DBC corpus validation remain outstanding. The DBC parser does not claim support for every extension syntax and does not validate CRC/checksums.
- No built-in DBC editor, DBC-signal-based transmission, or multi-DBC merge is included; each view supports one active DBC.
- Known SocketCAN limitation: received frames currently report channel 0, so multiple interfaces cannot be distinguished by that field.
- The Windows package includes `PCANBasic.dll` (© 2026 PEAK-System Technik GmbH) and `ControlCAN.dll` / `ControlCANFD.dll` (© 珠海创芯科技有限公司). Intellectual property belongs to the respective vendors; these DLLs are not covered by the project's MIT license.
- Supported build targets are Windows/MinGW and Linux/GCC; MSVC and macOS are not supported. Driver, disconnect-detection, and runtime-library requirements vary by adapter; see the README and BUILD documentation.
