# QCanAnalyzer V2 详细设计说明

> 更新日期：2026-12-29
> 版本定位：本文记录 v2.0.0 的需求、实现与验证状态；不是所有硬件均已验收的承诺。阶段 2/3/4/5、工作区/SessionManager 持久化和阶段 6 自动化压力/回归已完成，Windows/MinGW 本地通过；GitHub tag 工作流要求 Windows/Linux 构建与回归均成功后才创建发布。真机负载及更大 DBC 语料仍待专项验证。
> 标记约定：**已确认**表示用户已确认方向；**建议默认**表示推荐方案、仍可讨论；**待讨论**表示实现前需要产品决策。

## 1. 项目定位

QCanAnalyzer 是基于 Qt Widgets、C++17 和 qmake 的 Windows / Linux CAN 与 CAN-FD 调试分析工具。当前平台构建以 MinGW/GCC 为准；硬件适配器通过统一的 `CanInterface` 抽象接入。当前支持 PCAN、gs_usb、ZCANFD、ZCAN、SocketCAN，以及 Debug 构建中的 MockCAN。

项目使用 Qt Advanced Docking System 展示多个会话面板。硬件收发、接收报文表、软过滤、周期/限次发送和 CSV 导出属于现有会话功能。

## 2. 当前实现架构

```text
MainWindow
└── CanManager
    ├── 管理 CanSessionWidget 和对应 dock 标签生命周期
    └── CanConnectionManager
        └── CanConnection × M（每个物理 endpoint 一个）
            ├── 唯一的 CanInterface 子类实例（Pcan / GsUsb / ZcanFd /
            │   Zcan / SocketCan / MockCan）
            └── CanSessionWidget × N（订阅该连接的视图）
                ├── 视图独立标题 / 过滤器 / raw 表 / 发送
                └── 可选的 DbcDatabase（视图独立持有）
```

- `CanInterface` 是适配器抽象点；`CanConnection` 拥有唯一适配器实例并负责 open/close、状态与错误广播。
- `CanConnectionManager` 保证同一物理 endpoint 只创建并打开一次；共享参数冲突会显式拒绝。视图发送经 `CanConnection::sendMessage()`，成功发送只生成一个共享 TX 事件并广播。
- `CanManager` 管理会话 widget、dock 和视图标题；最后一个订阅视图解除后连接才关闭适配器。视图各自拥有标题、过滤、raw 表与 DBC 状态。
- `CanMessage::dlc` 表示**payload 字节数**，数据缓冲区容量为 64 字节；厂商 SDK 的 DLC 编码由适配器层归一化。
- 适配器接收和 UI 处理目前都在 GUI 线程：适配器轮询使用 `QTimer`，SocketCAN 使用 `QSocketNotifier`；不要假设已有接收工作线程。
- 当前 raw 报文表显示时间、方向、ID、DBC 解析状态、通道、类型、DLC 和原始数据；无 active DBC 时隐藏 DBC 列。会话内有 ID 软件过滤和原始帧发送区。
- 每个视图最多持有一个 active DBC，支持新建会话时可选加载以及 DBC 页选择/替换/重新加载/卸载、文件级诊断、raw 历史行分批重算。阶段 5 起 DBC 页是实时信号监视页：按 message → signal 组织并搜索，显示最新物理值/单位/最近更新时间与陈旧状态，带每视图 5000 条历史消息列表；双击 raw 帧或历史消息可打开帧信号详情，双击详情中的信号会切换到 DBC 页定位并高亮。
- 工作区可通过文件菜单保存/另存/打开为 JSON（视图配置 + ADS dock 布局），SessionManager 在应用配置目录独立维护历史会话 JSON，并在“会话管理器”对话框中支持新建、打开、删除记录。二者均记录 `schemaVersion`/`createdByVersion`，不兼容时备份并按目录搜索兼容备份；工作区打开前预检 endpoint，恢复时提示 DBC 重定位。

相关实现入口：[CanInterface](../can/caninterface.h)、[CanMessage](../can/canmessage.h)、[CanManager](../can/canmanager.cpp)、[CanConnection](../can/canconnection.cpp)、[CanSessionWidget](../ui/cansessionwidget.cpp)、[DbcDatabase](../dbc/dbcdatabase.h)、[新建会话对话框](../ui/sessionconfigdialog.cpp)。

## 3. V2 已确认需求与落地状态

> 截至 2026-12-29，阶段 2 的共享连接、阶段 3 的多视图/创建流程、阶段 4 的 DBC 生命周期与 raw 四态、阶段 5 的 DBC 实时信号监视/导航、工作区与 SessionManager 持久化已落地；阶段 6 自动化压力/回归已补齐并通过 Windows/MinGW 本地验证。每个 release tag 的 Windows/Linux CI 必须通过后才会创建发布；真机硬件验证仍待完成。下列条目保留完整需求文本与验收边界。

### 3.1 DBC：导入解析，不内置编辑器

- 暂不开发内置 DBC 编辑器；用户从外部工具创建/维护 `.dbc` 文件。
- DBC 文件是**会话级可选配置**：新建会话时可以选择，也可以跳过；会话打开后仍可在 DBC Tab 中加载、更换、重新加载或卸载。
- 新建视图时首次加载 DBC 失败会弹窗提示原因，但仍允许创建 raw 会话；该视图不激活此 DBC，可在 DBC Tab 重试。
- **V2 首版每个会话视图只支持一个 active DBC**；多 DBC 合并解析作为后期目标，届时需另行定义 ID/报文冲突处理、来源优先级和 UI 管理方式。
- 没有生效 DBC 时，DBC Tab 的文件选择区域保持可用，其他内容区域显示遮罩/引导；不影响 raw 页面收发。
- DBC Tab 是**实时信号监视页**（阶段 5 已实现），而不是编辑器；主区按 message → signal 分组并可搜索，默认显示所有定义信号，“未收到”信号明确标注，另有每视图最多 5000 条的可滚动历史消息列表。细节见第 8 节。
- 会话的 DBC、解析缓存和信号最新值状态彼此独立；同一帧可以在不同会话视图中用不同 DBC 解码。
- **解析库已接入（阶段 4）**：采用维护 fork [`greyskysoul/dbclib`](https://github.com/greyskysoul/dbclib) 的 `qcananalyzer-v2` 分支（固定提交 `c255613`，基于上游 `8c111ec`，含 MinGW 8.1 与空 Network 修复），以 git submodule 放在 `libs/dbclib` 并由 qmake 直接编译。应用层 `DbcDatabase` 每次用全新 `DbcFile` 解析、按 `(CAN ID, 标准/扩展格式)` 建索引，并自行完成 payload/位域校验、位提取、mux 活动分支、范围/枚举与诊断，不直接依赖库内的解码/查找路径。发布 tag 的 Windows/Linux 工作流结果是每个版本的验收门槛；更大真实语料回归仍待完成。

### 3.2 raw 帧 DBC 解析状态

**已实现（阶段 4）**：生效 DBC 时 raw 帧表显示解析状态列；无 active DBC 时该列隐藏。匹配使用 **CAN ID + 标准/扩展帧格式**，不只比较数值 ID。状态列具备四色、tooltip 与 Qt 可访问文本；切换 DBC 后对已有 raw 行按 128 行为一批重算。

| 状态 | 含义 | 典型情况 |
| --- | --- | --- |
| 灰色 `?` | 当前 DBC 中没有匹配的报文定义 | ID 或标准/扩展格式不匹配 |
| 绿色 `✓` | 已找到定义，payload 足够，当前有效信号全部成功解码 | 多路复用报文解当前 mux 分支属于正常成功 |
| 红色 `×` | 已匹配定义，但发生结构性解码失败 | 接收 payload 短于 DBC message 声明长度、信号位域超出实际 payload、定义无效 |
| 黄色 `!` | 已匹配，但仅部分解析或存在警告 | 接收 payload 长于 DBC message 声明长度、DBC 语法不受支持、信号值域警告等 |

状态列描述 DBC 层的**定义匹配/结构解码结果**，不等价于 CRC、校验和或应用协议正确性。DBC 通常不描述这些算法。超出 DBC min/max 或遇到未知枚举值，不应自动视为结构解析失败；保留可解出的数值并在 tooltip/信号详情中说明。接收 payload 长于定义长度时标 `!`，仍解码定义范围内的信号，并在 DBC 界面提示长度超出、数据可能有误；多出的字节不按 DBC 信号解释。

### 3.3 raw 帧到信号监视的导航

**已实现（阶段 5）**。以下为已确认交互：

采用已确认的两步交互：

1. 在 raw 页面双击帧，显示该帧的信号详情（只列出成功解出的信号及其值/单位/枚举）。
2. 在信号详情中双击具体信号，切换到 DBC Tab，定位并高亮对应的 DBC 信号监视项。

不匹配或结构解码失败的帧没有可供此导航的成功信号；若为 `!` 部分解析，只允许从实际成功解出的信号跳转。

实现细节：帧信号详情是非模态窗口，可同时打开多帧；CAN 帧原始信息（时间、方向、ID/帧格式、DLC、通道、原始数据）放在默认折叠的可展开区域。详情按当前 active DBC 重新解释该历史帧（而不是取实时最新值），因此切换 DBC 后即使批量重算尚未处理到该行，信号名与位定义也一致。从历史消息列表双击同样打开该详情。导航时清空信号搜索、展开目标报文分组、选中目标信号并短暂高亮约 1.6 秒。

### 3.4 一个物理接口支持多个会话视图

**已实现（阶段 2/3）**，包括共享连接、独立视图过滤器/标题、last-view close、连接级错误广播与 TX 单一事件分发。

目标语义是：**一个物理 CAN 接口/通道只建立一个底层连接，可被多个会话视图订阅**。会话不再拥有独立硬件适配器实例。

```text
CanConnectionManager
└── CanConnection（每个物理 endpoint 一个；唯一打开适配器）
    ├── Session View A（独立标题、过滤器、DBC、raw 表、信号监视）
    └── Session View B（独立标题、过滤器、DBC、raw 表、信号监视）
```

- 连接层拥有适配器、物理设备/通道、共享连接参数、连接状态和硬件生命周期。
- 会话视图各自拥有用户标题、软件过滤器、报文表、DBC 和实时信号状态。
- 每个底层 RX 帧广播到所有订阅视图；每个视图再独立过滤和解码。不要为第二个视图重复打开同一 endpoint 或重复启动驱动轮询。
- 任意视图发送成功的 TX 帧应以一致的方向/时间信息分发到所有相关视图；需要防止适配器 TX 回显造成重复显示。
- 关闭一个视图只解除其订阅；最后一个视图关闭后才关闭实际硬件连接。设备断开/连接错误由所有订阅视图一致感知。
- 波特率、CAN-FD/数据域等属于共享连接配置，不可在多个视图中静默设置成不同值。新视图复用已有连接时显示既有配置；若需要重配，应明确告知会影响其他视图。
- 创建视图时可设置会话标签标题；标题与设备名/连接对象分离。默认标题可以来自设备/通道，并为同一接口的后续视图生成可区分的后缀。
- 具体 endpoint key 应基于适配器类型和稳定设备/通道身份，而不是只用显示名称；需尊重仓库中 `CanDeviceInfo::channel` 的复合编码以及 PCAN handle 特例。

## 4. V2 目标、范围与原则

### 4.1 目标

1. 同一物理 CAN 接口只建立一个底层连接；多个会话作为独立视图订阅同一帧流。
2. 每个视图拥有独立标题、软件过滤器、DBC 文件、raw 报文表和实时信号监视状态。
3. 支持从 DBC 文件建立报文/信号定义，按四态标记 raw 帧解析结果，并能从已解析信号导航到实时监视项。
4. 保留现有原始 CAN 收发能力；DBC 功能是上层解释与监视，不改变每种适配器的硬件收发语义。
5. 引入工作区，支持将工作区保存、载入和打开为 JSON 文件。
6. 新增会话管理器，以 JSON 保存历史打开过的会话，并支持新建、打开、删除等管理操作。

### 4.2 非目标

- **不做内置 DBC 编辑器**；DBC 文件由外部工具维护。
- 不自动从总线流量推测信号名称、比例、单位、校验算法或生成 DBC。
- DBC 本身不描述任意 CRC/校验和/跨帧状态机；V2 不承诺通用应用层协议校验。
- **按 DBC 信号值编码并发送**不纳入 V2 首版，列入后期计划；V2 首版继续保留原始 CAN 帧发送。
- 不为了共享接口而为每个视图重复打开 adapter、重复轮询同一通道或重复注册硬件回调。

### 4.3 关键原则

- `CanMessage` 原始帧是共享连接向上分发的基础事实；每个视图在此之上独立执行软过滤和 DBC 解码。
- 连接级设置只能有一个生效值；视图级设置不能静默改变其他视图正在使用的物理连接。
- DBC 文件解析错误、信号范围告警和底层 CAN 设备错误是不同类别，UI 与 API 不得混成一个“解析失败”。
- 文档、界面和测试明确区分 v1.1.0 历史版本能力与 v2.0.0 已实现功能及尚未完成的验证。

## 5. 目标架构与所有权

```text
MainWindow
├── CanManager
│   ├── 管理运行中的 SessionView / dock 标签 / 视图标题
│   └── CanConnectionManager
│       └── CanConnection × M（每个物理 endpoint 一份）
│           ├── 唯一的 CanInterface 子类实例
│           ├── adapter open / close / 状态与错误
│           └── SessionView 订阅者 × N
│               ├── View A：过滤器 A + DBC A + raw 表 A + 信号状态 A
│               └── View B：过滤器 B + DBC B + raw 表 B + 信号状态 B
├── SessionManager
│   └── 管理持久化的历史会话记录（JSON；新建/打开/删除）
└── Workspace
    └── 工作区 JSON（保存/载入/打开；与单个会话记录的关系待定）
```

### 5.1 物理 endpoint 标识

**建议默认：**endpoint key 至少包含 adapter 类型、稳定设备标识和接收 CAN 通道。不要使用会变化的 UI 文本作为唯一标识。需要适配现有 `CanDeviceInfo::channel` 复合编码，并单独正确处理 PCAN 16 位 hardware handle。

如果某个 adapter API 一次打开的对象是“整台多通道设备”而不是单通道，应明确 connection 的拥有粒度，并为每个 RX 通道建立 view 订阅关系；不能只按数值 channel 粗略合并。

### 5.2 连接级与视图级状态

| 连接级（多个视图共享） | 视图级（每个会话独立） |
| --- | --- |
| adapter 实例、设备/通道、连接/断开状态 | 自定义会话标题 |
| 仲裁域/数据域波特率、CAN-FD 配置 | 软件 ID 过滤和通道显示选择 |
| RX 数据源、连接错误、设备恢复 | DBC 文件与解析状态 |
| 成功发送的底层结果 | raw 表、计数、滚动位置、选中帧 |
| endpoint 的硬件生命周期 | 实时信号最新值/陈旧状态 |

创建视图复用已打开的 endpoint 时，沿用共享连接的实际参数；所有会导致连接重启的参数（包括仲裁域/数据域波特率和 CAN-FD 配置）显示为灰色且不可编辑，并提示该接口已被哪些会话打开。创建视图流程不得静默修改共享连接参数。V2 首版不提供连接级批量重配置或“断开所有使用者”操作；要变更参数，用户需先关闭该 endpoint 的所有视图，由最后一个视图关闭底层连接，再重新创建连接。

### 5.3 RX/TX 分发与生命周期

1. adapter 对 endpoint 只打开一次，接收回调/轮询也只运行一次。
2. RX `CanMessage` 交给共享连接后广播到该 endpoint 的所有订阅视图。
3. 每个 view 独立过滤、插入 raw 数据、更新本地 DBC 状态和信号值；一个 view 的过滤不得影响其他 view。
4. 任意 view 的 TX 必须经共享 connection 执行。发送成功后，统一产生一份 TX 事件并广播到所有相关视图（包括发送方），各 view 不再自行重复插入。
5. 仅在 adapter 能可靠识别本机 TX echo 时抑制该 echo；不得只凭 ID、payload 相同且时间接近就丢弃帧，以免误删总线上真实发送的相同帧。无法可靠识别的 adapter echo 不得用猜测性规则静默去重，其限制需明确记录和测试。
6. 关闭 view 仅解除该 view 的订阅。最后一个订阅者离开后，才停止 adapter 并关闭硬件资源。
7. 连接断线或 adapter 错误要广播给所有订阅视图；单个 view 的关闭不能伪装成底层设备断线。

### 5.4 工作区与会话管理器

- **工作区**是可保存、载入和打开的 JSON 文件。
- 新增的 **SessionManager** 负责历史打开过的会话记录，以 JSON 持久化，并支持新建、打开、删除等操作；它管理的是会话配置/记录，不是 CAN 帧历史，也不取代 `CanManager` 对运行中视图和 dock 生命周期的管理。
- 工作区与 SessionManager 是两个独立功能，分别使用 JSON 持久化；工作区不引用 SessionManager 的会话记录。
- 工作区文件由用户通过保存/另存为与打开操作选择路径；SessionManager 的历史会话 JSON 由应用自动维护在应用配置目录。
- 工作区和 SessionManager JSON 均记录 `createdByVersion` 与 `schemaVersion`，分别标识创建软件版本和 JSON 结构版本，用于判断兼容性并选择迁移路径；可转换时执行迁移，确认无法转换时先备份原文件，再创建新 JSON 文件。
- 仅在无法转换并准备重建时生成备份；备份名包含原文件名、软件版本和时间戳，首版不自动删除旧备份。
- 旧版本软件遇到由新版本创建且自身不兼容的配置时，主动查找可兼容的旧版本配置并提示用户选择；不可在未提示的情况下静默覆盖或重置配置。
- 兼容配置搜索仅检查本功能生成的备份：工作区在所选 JSON 同目录查找，SessionManager 在应用配置目录查找；匹配版本后提示用户选择。
- 工作区 JSON 保存其中各个会话视图的配置参数与界面布局，包括 endpoint/连接参数、视图标题、过滤设置、DBC 文件路径和 dock 排布；不保存 raw 历史消息或实时信号值。恢复后历史列表为空，信号在收到新帧前显示“未收到”。
- 工作区目录内的 DBC 文件在工作区 JSON 中保存为相对路径，目录外的 DBC 文件保存为绝对路径；SessionManager JSON 中的 DBC 路径保存为绝对路径。恢复时路径失效则提示用户重新定位文件。
- 打开工作区前先扫描并检查其中的全部 endpoint；完成预检后，对不可用项提示用户选择替换为当前可用的 endpoint，或跳过恢复该 endpoint 对应的会话。处理完选择后再恢复工作区并自动连接；多个视图复用同一 endpoint 时仍只打开一次底层连接。

**实现状态（2026-12-29，已完成）**：工作区文件格式标识为 `QCanAnalyzer.Workspace`，当前 `schemaVersion` 为 1，包含 `dockStateXml`（ADS `saveState(1)`）和 `views` 数组；每个视图保存稳定 `id`、标题、endpoint、连接参数、过滤设置（`passAll`/`idText`/通道使能）、DBC 路径（工作区内相对、工作区外绝对）、`autoScroll` 与 DBC 分栏尺寸，不包含 raw 历史或实时信号值。SessionManager 文件位于 `QStandardPaths::AppConfigLocation/session-manager.json`，格式标识 `QCanAnalyzer.SessionManager`，`records` 数组保存同等的会话配置与 `lastOpened`（DBC 路径始终绝对）。应用启动时读取会话历史；无法转换或由更新版本创建时不修改原文件，按目录搜索应用生成的兼容备份并提示选择，否则询问是否先备份再新建空文件（拒绝则本次运行禁用写入）。备份名为 `<原文件名>.backup-v<软件版本>-<yyyyMMdd-HHmmss>[-N].json`，首版不自动清理；保存工作区时若目标文件存在但无法转换，也先备份再覆盖。当前仅存在 schemaVersion 1，迁移函数按版本预留但尚无旧版本可迁移；更高版本会被拒绝并走备份/查找流程。新会话创建、工作区恢复和历史会话打开都会更新 SessionManager 记录，视图关闭时用最终配置更新记录；会话管理器对话框支持新建会话、打开记录（复用运行中的同 id 视图或按配置恢复）和删除记录。打开工作区前按视图引用的适配器类型扫描 endpoint（不可用时补扫其他支持的适配器，并纳入当前运行连接），不可用项通过端点替换对话框逐项选择替换或跳过；恢复时对缺失 DBC 文件提示重新定位或跳过该 DBC，创建失败的视图收集错误并提示。DBC 监视页分栏尺寸随工作区保存，dock 布局通过视图 `viewId` 映射到 dock objectName 后恢复，失败时回退默认布局并提示。

## 6. 主要用户流程

### 6.1 创建会话视图

所有会话视图使用统一的新建窗口，不按 endpoint 是否已打开拆分“复用/新建”入口。用户选择已被占用的 endpoint 时，所有会导致连接重启的参数（包括波特率和 CAN-FD 配置）显示为灰色且不可更改，并提示“已被 xxx 会话打开”；若有多个视图订阅该 endpoint，应显示相关会话。新视图复用现有连接，不重复调用 `open()`。选择未被占用的 endpoint 时，可设置设备、通道、波特率和 CAN-FD 参数并创建连接。V2 首版没有批量断开/重配置操作；需要不同参数时，先关闭该 endpoint 的所有视图，再重新创建连接。

创建视图时可同时填写视图标题并可选 DBC 文件。标题为空时使用“设备名 + 通道名”；同一 endpoint 后续视图在标题后依次追加“视图 2”“视图 3”等序号。DBC 文件不是连接前置条件。

新建视图时若用户选择的 DBC 无法加载，弹窗提示错误原因，但仍允许创建 raw 会话；该 DBC 不进入有效状态，用户可在 DBC Tab 重试。

### 6.2 DBC 加载、切换与错误处理

- DBC Tab 顶部始终保留选择文件/替换文件入口；无有效 DBC 时只遮罩内容区，不遮住选择入口。
- 完整解析成功，或虽有非致命警告但仍得到可用定义时，才将新数据库原子切换为 active DBC；切换后旧 DBC 的信号值不能残留为新定义的当前值。
- 替换文件解析失败时弹窗提示失败文件与错误原因，但保留上一个有效 DBC 和监视值；若此前没有有效 DBC，则维持未加载遮罩。
- 非致命警告或部分语法不支持但仍有可用定义时允许启用；DBC Tab 显示文件级诊断，实际受影响的帧标 `!` 并说明原因，未受影响的帧按正常结果显示。若无可用定义，则按加载失败处理。
- 成功切换 DBC 后，raw 表已有可见帧的解析状态应按新 DBC 重算，不能保留旧 DBC 的状态缓存。
- 要区分文件级语法错误、加载警告、单帧结构错误、信号值域告警和连接错误。

### 6.3 raw 帧与 DBC 信号导航

1. 用户双击 raw 帧，在当前会话中打开该帧的信号详情区域；只列出该帧实际成功解出的信号。
2. 详情展示信号名、物理值、单位、枚举文本；建议允许展开查看 raw signal value 和位定义。
3. 用户双击一个信号，当前 dock 切换到 DBC Tab，定位对应 message/signal，自动滚动到该项并短暂高亮。
4. `?` 和 `×` 没有成功解码信号，不提供信号跳转；`!` 允许对成功解码的部分信号跳转。

### 6.4 工作区与历史会话管理

- 用户可以将工作区保存为 JSON 文件；工作区独立记录各会话视图的配置参数与界面布局，包括 endpoint/连接参数、视图标题、过滤设置、DBC 文件路径和 dock 排布。
- 工作区通过用户选择的路径保存/打开；SessionManager 的会话历史 JSON 放在应用配置目录并由应用自动更新。
- 两类 JSON 均记录创建软件版本与独立的 `schemaVersion`；无法转换时先备份原文件，再创建新文件。旧版软件遇到新版配置时主动查找兼容的旧版本配置并提示用户。
- 备份只在无法转换、准备重建时生成；名称包含原文件名、软件版本和时间戳，首版不自动清理。
- 兼容备份的搜索范围限定为应用生成的备份：工作区同目录、SessionManager 应用配置目录；找到兼容项后提示用户选择。
- 工作区内 DBC 路径使用相对路径，外部 DBC 路径及 SessionManager 中的 DBC 路径使用绝对路径；路径失效时提示重新定位。
- 工作区不持久化 raw 历史消息或实时信号值；恢复后历史列表为空，信号在收到新帧前显示“未收到”。
- 用户可以通过 SessionManager 新建、打开或删除会话记录；SessionManager 将历史打开过的会话记录独立持久化为 JSON，与工作区互不依赖。
- 打开工作区前先检查全部 endpoint；对不可用项提示用户选择替换 endpoint，或跳过恢复对应会话。用户完成选择后恢复工作区并自动连接；多个 view 订阅同一 endpoint 时只进行一次底层连接。

**实现状态（2026-12-29，已实现）**：文件菜单提供“会话管理器…”“打开工作区…”“保存工作区”“工作区另存为…”。工作区打开/保存的 JSON 细节、版本/备份/迁移策略、endpoint 预检替换和 DBC 重定位流程见第 5.4 节实现状态。

## 7. DBC 四态语义与验证边界

生效 DBC 时才显示 raw 表 DBC 状态列；没有 active DBC 时建议隐藏该列，而不是让所有帧都显示 `?`。

| 状态 | 精确定义 | 例子 |
| --- | --- | --- |
| 灰 `?` | active DBC 中找不到匹配 message | ID 未定义，或同数值 ID 的标准/扩展格式不同 |
| 绿 `✓` | 匹配成功，当前 frame 的所有有效信号都能从完整 payload 解码 | 未激活的 mux 分支不算失败；未知 enum 仍可显示 raw/数值 |
| 红 `×` | 匹配 message 后，接收 payload 短于 DBC message 声明长度，或结构上不能完成解码 | payload 太短、信号 bit range 越界、定义中关键字段无效 |
| 黄 `!` | message 已匹配，但存在部分解码或需要用户注意的警告 | payload 长于 DBC message 声明长度、parser 不支持某段 DBC 语法、物理范围警告 |

### 7.1 匹配键

常规 message 至少按 **CAN ID + standard/extended frame format** 匹配。DBC parser 对 DBC 扩展 ID 的内部标记应在加载时规范化，raw 运行时不能直接把 DBC 文件中可能带标志位的原始编码当普通 CAN ID 比较。若后续支持 J1939 PGN 等特殊匹配，需明确是库的能力还是上层扩展，不得默默改变普通匹配规则。

### 7.2 红叉、黄叹号与 DBC 能力边界

- `×` 只描述结构解析失败，不表示总线帧 CRC 错、应用协议校验错误或 ECU 状态异常。
- DBC 的 min/max 通常描述信号物理范围；越界时信号可能仍能正确提取，应保留值并用 `!` 或字段级警告。
- 未知 `VAL_` 枚举值应至少保留数值，不能将整帧标记为 `×`。
- multiplexed frame 只解当前 mux selector 激活的信号；非当前分支信号未出现是正常行为。
- DBC 通常不描述 checksum、rolling counter 的校验算法；除非另加已定义机制，四态不得宣称验证了 CRC/校验和。

### 7.3 DLC / CAN-FD 长度

已确认的长度规则：接收 payload 短于 DBC message 声明长度时标 `×`；接收 payload 长于 DBC message 声明长度时标 `!`，解码定义范围内的信号，并在 DBC 界面提示长度超出、数据可能有误。额外字节不参与信号解码；该提示不等同于确认数据错误，因为 CAN-FD padding 或 DBC 定义不匹配也可能造成长度差异。

## 8. DBC 实时信号监视页

> 实现状态（2026-12-29）：阶段 5 已实现下列实时值、陈旧标记、搜索、历史消息列表与详情导航。DBC Tab 当前布局为：文件工具栏与解析摘要 → 可折叠的文件级诊断 → 信号监视区（搜索框 + message → signal 树 + 每 100ms 限频刷新 dirty 行）→ 历史消息列表（与 raw 表同源的视图内帧记录，最新在底部）。实时值只在收到新帧时更新；加载/切换/卸载 DBC 会重置监视状态为“未收到”，历史行重算不会回填实时值。未收到 → `未收到`，收到后 2 秒未更新 → `陈旧`（保留最近值与最近更新时间）；监听定时器 100ms 扫描一次。

已确认该 Tab 的主要职责是**实时值监视**，不是编辑器。已确认的首屏组织如下：

- 文件工具栏：文件名/路径、选择或替换、重新加载、卸载、解析摘要/诊断数量。
- 有效 DBC：主监视区以可搜索的 message → signal 结构组织信号，默认显示所有已定义信号，message 分组默认折叠；搜索支持报文 ID、报文名和信号名。列表至少显示 message ID、message/signal 名、当前物理值、单位、最近更新时间。
- 可选显示 raw value、枚举描述、信号值域状态；数值格式和精度需由具体信号配置决定。
- 从未收到的信号显示“未收到”，不显示伪造的 0；收到过但连续 2 秒未更新的信号标记为陈旧，同时显示最近更新时间。首版不提供单信号独立 timeout。
- 实时信号监视区之外保留可滚动的历史消息列表，每条收到的消息各占一行；每个 view 最多保留最近 5000 条，超出后淘汰最旧记录。首版按接收顺序追加，最新消息在底部，不提供排序、筛选或固定关注功能。双击某条历史消息打开详情窗口，默认显示该历史消息解码得到的信号值；CAN 帧原始信息（时间、方向、ID/帧格式、DLC、原始数据）放在可展开区域，不能用当前实时值替代历史值。
- 监视缓存按 session view 隔离。两会话可以读同一底层 RX 流，但分别使用不同 DBC、过滤器和信号状态。
- 无 DBC 时，只有文件选择工具栏可交互，内容区显示遮罩说明；加载失败时展示解析错误及重试入口。

监视界面布局随工作区保存（已实现：DBC 分栏尺寸随视图配置保存，dock 排布随工作区 `dockStateXml` 保存）；运行时 raw 历史消息和实时信号值不随工作区持久化。

## 9. 解析库候选评估

2026-12-29 的独立 PoC 结果见 [DBCLIB_POC.md](DBCLIB_POC.md)：上游 [`ihedvall/dbclib`](https://github.com/ihedvall/dbclib) 按现状未通过采用门槛。随后选定维护 fork [`greyskysoul/dbclib`](https://github.com/greyskysoul/dbclib) 的 `qcananalyzer-v2` 分支（固定提交 `c255613`，基于 `8c111ec`，含 MinGW 8.1 与空 Network 修复）作为 V2 集成基线并已以 git submodule 接入 qmake 构建。应用层 `DbcDatabase` wrapper 已落地（阶段 4）：不直接用库内查找/解码，统一由上层校验并提取，采用原子成功加载策略、失败保留旧库；部分语法错误但仍有可用定义的文件按警告启用。仍待完成 Linux/GCC CI 实测与更大语料回归。

**已确认门槛的执行状态：**独立 PoC 已完成；Windows/MinGW 8.1 已通过；Linux/GCC 集成尚未在本机实测，因此不宣称跨平台验收完成。许可证结论见 PoC 报告：核心库为 MIT，生成的 Bison 解析器带 GPLv3 及 Bison 特殊例外，发布前仍需按仓库实际链接方式复核第三方声明。

**已确认的兼容性策略：**V2 不承诺完整兼容所有 DBC。支持范围以 PoC 和实际样本/已知向量测试结果形成明确矩阵；标准/扩展帧、字节序、有符号数、缩放偏移、枚举、基础 mux 等常用能力优先验证。J1939 PGN、float/double、嵌套 mux、厂商属性等扩展仅在验证通过后承诺；未支持或部分支持时给出可解释诊断。

验证与仍需补齐的项：

1. 选取项目实际可能遇到的多个 DBC 样本，检查 message、standard/extended、字节序、signedness、scale/offset、enum、mux、attributes/comments 等支持情况。
2. 比对 Intel/Motorola、跨字节、有符号、64-bit 和 multiplexed 的已知向量。
3. 测 malformed/truncated/unsupported DBC 的诊断、部分加载行为和“保持旧 DBC 还是卸载”的调用策略。
4. 在支持的 Linux/GCC 和 Windows/MinGW 编译器上验证。项目是 qmake 工程；CMake 能构建库不等于能在应用的两个构建目标中无成本集成。
5. 检查源码、第三方依赖许可证、静态/动态链接和发布包依赖。

## 10. 性能、线程与数据一致性

- 当前 adapter 接收/UI 处理主要在 GUI 线程。V2 可先保留该模型，但共享连接 fan-out 会令每帧触发多个 view 更新，必须实际评估负载。
- connection 只做一次硬件接收和一次规范化；DBC signal extraction 使用 message ID 索引，不能每帧扫描所有 DBC 定义。
- raw 表保存原始帧及必要元数据；view 的解码结果可缓存，但缓存需带 active DBC generation/version，切换 DBC 时不得读到旧结果。
- 实时监视应更新信号最新值缓存并批量/限频刷新 view；禁止每个输入帧都全量刷新所有信号行。
- 报文表当前有行数上限，DBC 重算已有行应分批或后台计算，避免替换 DBC 后长时间阻塞 GUI。
- adapter error、disconnect、发送成功/失败应经共享连接有序广播；TX echo 仅在可可靠识别时抑制，不用 ID/payload/时间近似匹配单独丢帧。
- 没有用户许可前，不为实现多会话另起后台线程、阻塞式驱动调用或跨线程销毁 QObject；遵守当前 Qt 线程亲和性。

## 11. V2 推荐实施阶段

实施状态（2026-12-29）：阶段 1、2、3、4、5、工作区/SessionManager 持久化以及阶段 6 自动化压力/回归已完成（Windows/MinGW 本地通过）；每个发布 tag 由 Linux/GCC CI 验收后才会自动创建 release，真机硬件验证仍待完成。

1. **风险验证（完成）**：对 dbclib 和真实 DBC 做独立 PoC；建立解码状态边界与基准向量。
2. **共享连接核心（完成）**：抽离 connection manager/connection ownership；明确 endpoint key、attach/detach、参数冲突和 TX 分发；用 fake adapter 测“同一 endpoint 只 open 一次”。
3. **会话视图与创建流程（完成）**：支持新建/复用连接、独立标题和 view 的生命周期；完成 last-view close 与 connection-wide error fan-out。
4. **DBC 生命周期与 raw 四态（完成）**：可选加载/切换 DBC、诊断、历史 raw 行重算、四态 tooltip/颜色/可访问文本。阶段 4 回归：`tests/dbc_core_test` 112 项检查 0 失败，`tests/session_dbc_test` 82 项检查 0 失败；Windows Qt 5.15.2 + MinGW 8.1 Release 应用构建通过。覆盖 Intel/Motorola、有符号、64-bit、CAN-FD、枚举、mux 活动分支、短/长 payload、位域越界、未知枚举/范围警告、部分解析、切换 DBC、失败保留旧库和 300 行历史分批重算。
5. **信号监视与导航（完成）**：实时 DBC Tab（搜索、未收到/实时/陈旧、限频刷新）、每视图 5000 条历史消息列表、帧信号详情（含可展开原始信息）、raw/历史帧→信号详情→DBC 信号定位高亮。阶段 5/持久化后的回归：`tests/dbc_core_test` 119 项、`tests/session_dbc_test` 230 项、`tests/connection_core_test` 76 项、`tests/persistence_test` 116 项均 0 失败；Windows Qt 5.15.2 + MinGW 8.1 Release 应用构建通过。覆盖物理值格式化、实时/陈旧/未收到、mux 活动分支、范围/未知枚举告警、搜索（ID/报文名/信号名）、历史消息与历史值、DBC 切换重置、详情与导航、失败/`!` 帧导航边界、视图配置导出/应用、工作区相对/绝对 DBC 路径、schemaVersion 兼容与备份搜索、SessionManager 记录增删改与恢复。
- **工作区与 SessionManager 持久化（完成）**：工作区 JSON 保存视图配置与 ADS dock 布局；SessionManager 在应用配置目录维护独立历史会话 JSON；文件菜单接入保存/另存/打开工作区与会话管理器；实现 endpoint 预检/替换/跳过、DBC 失效重定位、版本不兼容时备份与兼容备份选择。详见第 5.4 节实现状态。
6. **压力与回归验证（自动化已实现，Windows/MinGW 本地通过）**：新增 `tests/stress_regression_test`（58 项检查），覆盖 6000 帧三视图高频流量、raw/history 5000 行限容、独立过滤、共享 TX 唯一事件、相同 RX 不被猜测为回显、DBC 重算与历史裁剪并发，以及最后一个视图直接析构的生命周期；发现并修复了视图析构期间共享连接 `closed` 回调重入已销毁控件的崩溃。Windows 本地基线为 connection 76、dbc 119、session 230、persistence 116、stress 58 项，均 0 失败。Windows/Linux CI 均配置 session、persistence、stress 回归并使用 `QT_QPA_PLATFORM=offscreen`；每个 release tag 的具体结果以对应 Actions 运行为准，真机硬件高频回显与更大真实语料仍待专项验证。

后续仍待解决：更大真实 DBC 语料回归；多视图真机高频负载与驱动回显专项验证；每次发布均需确认对应的跨平台 CI 通过。

如实施中发现共享 adapter API 或 DBC 库限制导致设计需改，先更新本规格再动代码；不应把旧架构的“一个 widget 一个 adapter”机械扩展成多次 open。

## 12. V2 验收标准

### 12.1 共享连接

- 两个以上 session view 选择同一物理 endpoint 时，底层 adapter 确认只 `open()` 一次、只启动一条接收路径。
- 两个 view 的软件过滤互不影响；同一报文在不同 DBC 中可以得到不同的 message/signal 解释。
- 关闭一个 view 后其他 view 继续收发；关闭最后一个 view 后 adapter 确实关闭。
- 一个 view 发出的成功 TX 由共享层生成唯一事件并广播；可可靠识别的 adapter TX echo 不产生重复项，且不能因相同 ID/payload/近似时间而误丢真实 RX 帧。
- 底层 disconnect/error 在所有订阅 view 里可见，重连/重建路径不留下失效订阅。
- 同 endpoint 参数冲突会显式处理，不会对已有 view 静默改变波特率或 CAN-FD 设置。

### 12.2 DBC 与界面

- 创建 view 可不选 DBC；未加载时 raw 页面正常工作，DBC Tab 的选择区可用、其他区域有遮罩。
- 有效 DBC 激活后 raw 状态列显示四态；未加载时状态列隐藏或明确不可用。
- 至少有测试覆盖 no-match、帧格式冲突、正常 decode、short payload、invalid signal bounds、unsupported/partial warning、mux branch 和 reload/recompute。
- raw double-click → signal detail；detail signal double-click → DBC Tab 对应项聚焦/高亮。
- DBC reload failure 不会静默丢失 last-known-good active file；诊断能指出文件/语法错误。
- 高速报文时，多个 view 仍能及时响应；不会因逐帧全量 UI 更新而持续卡顿或无限增长。

### 12.3 构建和维护

- Debug 和 Release 按项目支持的 Windows/MinGW、Linux/GCC 目标构建；未启用新开发者机器或 MSVC 承诺。
- 新增 C++ 源文件同步 `QCanAnalyzer.pro`；翻译、`.qm` 和 AI 指引按仓库约定处理。
- 对解析库做升级或替换时，保留可以复现的 DBC fixture/已知数据向量和回归测试。

## 13. 已确认决策与后续目标

已确认的后期目标：多 DBC 合并解析不纳入 V2 首版，待首版完成后再讨论冲突处理、来源优先级和管理界面。

已确认的项目任务：项目中的图标更换为 [Google Material Design Icons](https://github.com/google/material-design-icons)。

已确认的验证门槛：`dbclib` 完成独立 PoC 及实际 DBC、Windows/MinGW、Linux/GCC 和许可证验证前，不锁定为 V2 依赖。

已确认的连接约束：V2 首版不提供连接级批量断开或重配置；要变更共享参数，先关闭该 endpoint 的全部视图，再重新连接。

已确认的历史列表规则：首版按接收顺序追加、最新消息在底部，不提供排序、筛选或固定关注功能。

已确认的信号陈旧规则：未收到的信号显示“未收到”；收到后连续 2 秒未更新则标记为陈旧，并显示最近更新时间；首版不提供单信号独立 timeout。

已确认的 DBC 替换失败规则：弹窗提示错误原因，不清空当前已生效的 DBC 和监视值；若没有此前有效的 DBC，则维持未加载状态。

已确认的新建视图 DBC 加载失败规则：弹窗提示错误原因，仍允许创建 raw 会话；DBC 不激活，可在 DBC Tab 重试。

已确认的 DBC 部分支持规则：有可用定义的非致命警告数据库允许启用；DBC Tab 显示文件级诊断，仅实际受影响的帧标 `!` 并说明原因；无可用定义时按加载失败处理。

已确认的持久化需求：工作区与会话管理是独立功能；工作区 JSON 保存其中各会话参数（包括 DBC 路径）。打开前检查全部 endpoint，对不可用项由用户选择替换 endpoint 或跳过相关会话；选择完成后恢复工作区并自动连接。新的 SessionManager 独立以 JSON 保存历史打开过的会话并支持新建/打开/删除。

已确认的 TX 分发规则：成功发送后由共享连接生成唯一 TX 事件并广播给所有视图；仅抑制 adapter 可可靠识别的本机 echo，不以相同 ID/payload/近似时间作为单独去重条件。

已确认的后期目标：按 DBC 信号值编码并发送不纳入 V2 首版，列入后续计划；V2 首版保留原始 CAN 帧发送。

已确认的 DBC 兼容性策略：不承诺全格式兼容；支持矩阵由 PoC、真实 DBC 样本和已知向量测试确定，扩展能力验证通过后才承诺，未支持项给出可解释诊断。

已确认的工作区保存范围：保存会话配置和界面布局（含 DBC 路径及 dock 排布），不保存 raw 历史消息或实时信号值；恢复后历史列表为空，信号等待新帧。

已确认的 JSON 文件管理方式：工作区由用户选择路径保存/打开；SessionManager 的历史会话 JSON 由应用自动维护在应用配置目录。

已确认的 DBC 路径规则：工作区目录内的 DBC 保存相对路径，目录外的 DBC 及 SessionManager 记录中的 DBC 保存绝对路径；失效时提示重新定位。

已确认的 JSON 兼容性规则：工作区与 SessionManager JSON 记录 `createdByVersion` 和 `schemaVersion`；无法转换时先备份原文件，再创建新文件。旧版软件遇到新版配置时主动查找兼容的旧版本配置并提示用户。

已确认的兼容配置搜索范围：只搜索应用生成的备份；工作区在原 JSON 同目录查找，SessionManager 在应用配置目录查找，找到兼容项后提示用户选择。

已确认的备份规则：仅在无法转换并准备重建时备份；名称包含原文件名、软件版本和时间戳；首版不自动清理旧备份。

## 14. 后续 AI 开发要求

1. 本文记录 v2.0.0 的设计与实现；后续未实现功能必须明确标为规划，不得混写成当前能力。
2. V2 改动需按本文确认项与待讨论项工作；遇到关键决策没有答案时，先询问或按建议默认提出方案，不要自行扩大范围。
3. 共享连接落地前，不得让多个 `CanSessionWidget` 各自对同一物理 endpoint 调用 `open()`；先抽离连接所有权、订阅和 last-view 生命周期。
4. `dbclib` 已固定为 v2.0.0 的集成依赖；升级或替换前仍须补齐 Linux/GCC、真实 DBC 语料和许可证发布核查。
5. 不内置 DBC 编辑器；不隐式增加 DBC signal TX、CRC 插件或多 DBC 冲突规则。
6. 所有新增/删除 C++ 文件同步更新 `QCanAnalyzer.pro`；保持 Qt 5.15+/C++17、MinGW/GCC 和当前 Qt 翻译约定。
7. 每次实现阶段完成后，更新本规格的已确认/已实现状态、验收结果和剩余问题；共享连接落地后同步重写“当前实现架构”。
