# dbclib 独立 PoC 验证报告

日期：2026-12-29  
候选仓库：<https://github.com/ihedvall/dbclib>，提交 `8c111ecedf4e5919d66545281374a82fc36447d0`（2026-11-27，MIT）  
验证环境：Windows 11（NT 10.0.26300）；Qt 5.15.2 + MinGW 8.1.0（项目 CI 使用的 Windows 工具链）；CMake 4.4.3；另用 MinGW 13.1.0 对照  
对照实现：cantools 46.0.0（作为独立解码/解析参照），canmatrix 与 opendbc 样本

> 本报告只记录验证结果。`dbclib` 仍是候选，未写入构建依赖、未拷贝进项目、未修改设计基线。  
> PoC 脚手架、样本和原始结果位于被 `.gitignore` 忽略的 `build/dbclib-poc/`（本机保留，清理 `build/` 会丢失）。

## 结论摘要

**按当前门槛，dbclib 不能按现状采用。**

- 常见 DBC 解码能力表现良好：用 116 个双方都能解析的 DBC、14,443 帧、87,530 个信号值与 cantools 对比，未命中帧 0，数值不一致仅 12 处，全部来自 cantools 扩展的 16-bit float（`floating_point_16.dbc`）。
- 但存在必须处理的硬问题：
  1. **项目实际使用的 MinGW 8.1 编译失败**（`std::from_chars(double)` 不存在）；需要本地 fork 修补。
  2. **空文件、纯垃圾内容、UTF-16 文件调用 `DbcFile::ParseFile()` 直接访问冲突崩溃**（无 C++ 异常可捕获）。
  3. **库内标准/扩展帧查找不区分帧格式**；与设计要求的“CAN ID + 标准/扩展格式”匹配键冲突，必须由上层自建索引。
  4. **短 payload 不报错**：缺失字节按 0xFF/上一帧残留解码；DBC 定义越界也不校验，存在越界读。
  5. **mux 非活动分支保留上一帧的值且仍标 `Valid()==true`**；越界值会把 `Valid()` 置 false；部分解析失败仍保留部分定义。这些都需要上层 wrapper 补齐四态语义。
- **Linux/GCC 未在本机验证**（无 WSL/Docker/远程主机），项目 qmake + Linux CI 集成仍是未关闭门槛。

建议：**不要直接锁定 dbclib 为 V2 依赖**。若坚持使用，需 pin 一个带补丁的 fork + 上层 wrapper，并在项目 Windows/Linux CI 上回归；否则按项目现有设计自研一个范围受限的 DBC 解析/解码层更可控（PoC 的样本与已知向量可直接复用）。

## 1. 构建与集成验证

| 目标 | 结果 | 说明 |
| --- | --- | --- |
| CMake + MinGW 8.1.0（Qt 5.15.2 自带） | **失败** | `dbcflexer.cpp:1359`：`std::from_chars(char*, char*, double&)` 在 GCC 8 的 `<charconv>` 只有整型重载；`src/dbcflexer.l:179` 同源 |
| 8.1 + 单点替换 `strtod`（`src/dbcflexer.l/.cpp` 各一处 + `<cstdlib>`） | **成功** | 静态库构建、curated 向量批处理输出与 MinGW 13.1 构建逐字节一致；说明 8.1 的阻塞点主要就是浮点 `from_chars` |
| qmake + Qt 5.15.2 + MinGW 8.1（使用打过上述补丁的静态库） | **成功** | 最小 qmake console 工程仅需 `INCLUDEPATH` + `LIBS += -ldbc`，无 Qt 模块依赖，链接/运行正常；PoC 的 `probe.cpp` 需避开 GCC 8 不完整的 `<filesystem>` 头（PoC 自身问题，非 dbclib） |
| CMake + MinGW 13.1.0 | **成功** | 产出 `libdbc.a`（415,666 字节），默认选项下无警告输出 |
| Linux GCC（项目 CI 的 ubuntu-22.04 + Qt 5.15.2） | **未验证** | 本机无 Linux 环境；dbclib 核心源码未发现平台专属代码、无第三方依赖，但这不等于项目 qmake 目标已实测通过 |
| 解析耗时（Release，含进程启动） | 可接受 | 788 KiB / 331 报文 / 2150 信号：约 63 ms；227 KiB / 294 报文 / 2720 信号：约 28 ms |

上游 CI 只构建 CMake + Ninja（Linux/Windows，vcpkg），不覆盖本项目的 qmake + Qt 5.15.2 / MinGW 8.1 组合，因此“上游能编”不能替代上表。

## 2. DBC 解析覆盖

样本共 156 个 DBC：cantools 测试集 94、canmatrix 4、opendbc 58。

| 来源 | dbclib 成功 / 总数 | 比例 |
| --- | --- | --- |
| cantools | 79 / 94 | 84.0% |
| canmatrix | 4 / 4 | 100% |
| opendbc | 52 / 58 | 89.7% |
| **合计** | **135 / 156** | **86.5%** |

与 cantools 严格模式交叉：双方都成功 116，仅 dbclib 成功 19，仅 cantools 成功 16，双方都失败 5。  
135 个成功文件中，dbclib 读到 4,233 个报文、27,662 个信号、1,050 个扩展帧报文、86 个长度 > 8 的 FD 报文、2 个标记为 J1939 的文件。

### 2.1 dbclib 解析失败（21 个）按原因分类

| 数量 | 原因 | 代表文件 |
| --- | --- | --- |
| 9 | `SG_MUL_VAL_` 的逗号分隔范围不支持（扩展 mux）；语法停在 `,` | `multiplex.dbc`、`multiplex_2.dbc`、`bus_comment.dbc`、`issue_184_extended_mux_multiple_values*.dbc` 等 |
| 3 | `BA_DEF_ ... INT` 的上下界写成科学计数法（如 `1e+09`） | `FORD_CADS.dbc`、`FORD_CADS_64.dbc`、`big_numbers.dbc` |
| 2 | `BA_REL_` / `BU_BO_REL_` / `BU_EV_REL_` 关系属性 | `BU_BO_REL_Message.dbc`、`BU_EV_REL_.dbc` |
| 2 | `BA_ "..." EV_ ...` 环境变量属性 | `long_names.dbc`、`string_attribute_escaping.dbc` |
| 1 | 未加引号的属性值 | `unquoted_attributes.dbc` |
| 1 | 报文名以数字开头（`2017_5`） | `mazda_2017.dbc` |
| 1 | 信号名以数字开头（`0_COUNTER`） | `psa_aee2010_r3.dbc` |
| 1 | `CM_` 后缺分号，后续 `BO_` 无法解析（cantools 也拒绝） | `toyota_radar_dsu_tssp.dbc` |
| 1 | 裸 `m` mux 标记触发 `std::stoi` 异常，报 `Internal error. Error: stoi`（无行号） | `vw_pq.dbc` |

其中 9 个扩展 mux 语法失败会直接影响“基础 mux 之外的扩展能力”；设计已把扩展 mux 列为按验证结果决定是否承诺的能力，不应在 V2 首版承诺。

### 2.2 解析宽松度与“无可用定义”

- 仅 dbclib 成功的 19 个文件中，许多是 cantools 因结构性错误拒绝的：信号重叠、信号超出报文长度（如 `bad_message_length.dbc`）、标准帧 ID 超过 11 位（如 `issue_199.dbc`）、`j1939.dbc` 的信号越界等。dbclib 都静默接受，**不提供定义有效性诊断**。
- 只有 `VERSION ""` 的文件：`ParseFile()` 返回 true，但报文数为 0。按设计“无可用定义按加载失败处理”，需上层自行判定。
- 文件有语法错误时，`Network` 仍带着出错前已经解析出的部分报文/信号（`partial_then_error.dbc`：返回 false，但留下 2 个报文 2 个信号）。**没有 warnings 列表，也没有“部分语法不支持但可继续”的恢复模型**，解析在第一个语法错误处停止，只保留一个 `LastError()` 字符串。
- 长名属性 `SystemMessageLongSymbol` / `SystemSignalLongSymbol` 不被 dbclib 采用（它保留 DBC 32 字符限制内的原始短名）；cantools 会用属性替换为长名。差异集中在 4 个长名 fixture，不是解码错误，但若 UI 需要长名需上层自行读取这些属性。
- Vector 伪报文 `BO_ 3221225472 VECTOR__INDEPENDENT_SIG_MSG`（0xC0000000，长度 0）会被 dbclib 当成一个 29-bit 扩展帧报文暴露；需按上层规则过滤。

### 2.3 错误/崩溃行为（各用例独立进程执行）

| 用例 | 结果 |
| --- | --- |
| 空文件 `empty.dbc` | **崩溃**，退出码 `-1073741819`（0xC0000005 访问冲突） |
| 纯垃圾文本 `garbage.dbc` | **崩溃**，同上 |
| UTF-16LE 编码的合法 DBC | **崩溃**，同上 |
| UTF-8 BOM + 合法 DBC | 解析成功（BOM 被忽略） |
| 不存在路径 | 返回 false，`LastError()` 给出路径；**旧的 `Network` 保留** |
| 合法文件 → 解析失败文件（同一 `DbcFile` 复用） | 返回 false，但旧的 5 个报文被替换成失败文件的部分 2 个报文（`Good`、`Broken`） |
| 合法文件 → `version_only.dbc` | 返回 true，旧的 5 个报文被替换为空 `Network`（0 报文） |
| 合法文件 → 空文件（同一对象复用） | **崩溃**，同上 |

根因：`src/dbcfile.cpp:35-36` 在 `scanner.ReleaseNetwork()` 为 null 时仍解引用 `network_->Filename(...)`；解析器在尚未执行任何语义动作（未调用 `GetNetwork()`）时返回 null。空文件/垃圾文件/UTF-16 都无法触发语义动作，因此崩溃。该崩溃发生在库内，调用方无法用 C++ 异常捕获。

**结论：必须使用全新 `DbcFile` 对象解析候选文件，成功后原子交换；并且要避免把未做前置检查的空/未知编码文件直接交给 `ParseFile()`。** 但垃圾文本同样崩溃，纯文件大小/扩展名检查不足以完全防护，稳妥方案是修补库或在 fork 中处理 null `Network`。

## 3. 已知向量与语料解码比对

### 3.1 手工已知向量

自建 `fixtures/core_vectors.dbc`（5 个报文、25 个信号）与 `out_of_range.dbc` 覆盖：

- 标准 11-bit：Intel 无符号/有符号、跨字节 12-bit、非字节对齐、Motorola 16-bit
- Motorola：12-bit 无符号、12-bit 有符号、20-bit 跨 3 字节、4-bit 子字节
- CAN-FD 64 字节：第 8 字节之后的信号（bits 64+）、32-bit 有符号、64-bit 有符号/无符号（Intel/Motorola）、float32、double
- 枚举（含缩放枚举）、基础 mux（`M` / `m0` / `m1`）、物理范围越界、未知枚举值

结果（详细见 `results/vectors.log`）：

| 检查项 | 结果 |
| --- | --- |
| 与 cantools 的数值比对（core_vectors 的 9 个帧，含 FD 64 字节帧） | **0 个数值不一致** |
| 11-bit Intel/Motorola 手算向量 | 全部一致（如 `LeS16=0x01f4` → 40.0；`BeU12=0xabc` → 2748；`BeS12=0x800` → -2048；`BeU20=0x12345` → 74565） |
| FD 64 字节帧（bits 64+、float、double、64-bit 整数） | 全部一致 |
| 枚举 `State=2` | 物理值 2，`EngValue(string)` 得 `"Fault"` |
| **缩放枚举** `ScaledState`（scale 0.5）raw=2 | 物理值 1.0；但 `EngValue(string)` 仍返回枚举标签 `"Two"`（`src/signal.cpp:300-303` 未判断 `IsEnumerate()`） |
| 越界值 150（范围 0..100） | 数值/原始值仍可读（raw 150、eng 150），`IsOutOfRange()==true`，**`Valid()==false`** |
| 未知枚举值 7 | `Valid()==true`，数值 7，无枚举文本；`EngValue(string)` 回退为 `"7"`（符合“未知枚举不误报为失败”） |
| 基础 mux 0→1→2 连续帧 | 值正确；但切到 mux=2 后，上一帧的 `MuxA`、`MuxB` 仍 `Valid()==true` 且保留旧值 |

### 3.2 语料级盲测比对

对 116 个 cantools 与 dbclib 都解析成功的 DBC：每个报文生成 5 组确定性字节（全 0、全 FF、全 55、递增、固定随机），再用 cantools 与 dbclib 分别解码比较。

- 帧数：14,443；dbclib 全部能按 `(frame_id, is_extended_frame)` 找到对应报文，**未命中 0**
- 比对信号值：87,530 个
- **数值不一致：12 个，全部集中在 `floating_point_16.dbc` 的 3 个 16-bit float 信号**（dbclib 把 `SIG_VALTYPE_ 1` 当 32-bit float 读取，不检查信号位宽；见 `src/dbcparser.y:438-455`）。DBC 规范中 `SIG_VALTYPE_ 1` 对应 32-bit float，这个 fixture 是 cantools 的 16-bit half-float 扩展；结论是 dbclib 对位宽 16 的 float 会静默算错，应在上层把非 32-bit 的 float 定义标为不支持/警告。
- 其中 2,501 个信号（2.9%）被 dbclib 标为越界（`Valid()==false`）。如果上层直接把 `Valid()==false` 当结构解码失败，会把近 3% 的正常越界值误报成红叉。
- 40 帧报文名不一致 + 65 个信号缺失，全部来自 4 个使用 `System*LongSymbol` 属性的长名 fixture（`issue_784.dbc`、`long_names_multiple_relations*.dbc`、`mod_name_len_src.dbc`），原因见 2.2。
- 133 帧出现 dbclib 比 cantools 多出的“非活动 mux 分支信号”，共 1,043 个；原因见 3.3。

### 3.3 实证到的关键 API 语义问题

1. **标准/扩展帧查找不区分格式**
   - `network.GetMessageByCanId()`（`src/network.cpp:69-77`）只比较 `CanId()`，而 `Message::IsExtended()` 依赖 `Ident()` 的 bit31；`DbcFile::ParseMessage(DbcMessage)` 内部直接调用它（`src/dbcfile.cpp:174`），且 `DbcMessage` 本身没有扩展帧标志字段。
   - `id_collision.dbc`（标准 0x123 与扩展 0x123 各定义一条）：库路径只能命中标准报文；`only_ext.dbc` 中仅定义扩展 0x91 时，传入数值 0x91 的帧会命中扩展定义。
   - **可行绕过**：上层自建 `(CanId, IsExtended) -> Message*` 索引，取到 `Message*` 后调用 `Message::UpdateData` + `Message::ParseMessage`；PoC 已用该路径完成全部解码比对。但这与设计“匹配键包括帧格式”的要求一致的是上层实现，不是库开箱即用。

2. **短/长 payload 没有诊断**
   - `Message` 构造时按 DBC 声明长度用 0xFF 填满 `data_`（`src/message.cpp:222-224`）；`UpdateData()` 只覆盖传入的字节（`src/message.cpp:230-244`），不校验长度，也不清除未覆盖字节。
   - 8 字节报文的定义只收到 2 字节：返回成功，剩余 6 字节按 0xFF（或同一 `Message` 上一帧的残留）解码，得到诸如 `LeS16=-35.4`、`LeU12=4095`、`BeU16=32767.5` 的“有效”值；64 字节 FD 报文只收到 8 字节时，其余信号按 0xFF 解码（float/double 甚至得到 NaN），同样没有错误标志。
   - 接收数据长于声明长度时，超出部分不会进入 `Message` 的 `data_`（只复制前 `NofBytes()` 字节），不会导致越界，但库也不会告知“长度超出”。
   - 结论：长度检查（短 → `×`，长 → `!`）必须由上层在调用库之前/之后完成；短帧不应调用库解码。

3. **DBC 定义有效性不检查 / 位提取无边界检查**
   - `zero_len_signal.dbc`（`0|0`）解析成功；`short_signal.dbc`（报文 1 字节、信号 0|16）解析成功；`DbcHelper::RawToUnsigned/RawToSigned/RawToFloat/RawToDouble`（`src/dbchelper.cpp:432-608`）直接用 `raw[byte]` 按位索引，**没有任何长度参数或 bounds check**。解析成功后若定义越界，解码会读越界堆内存（UB，可能崩溃或读出垃圾值；本机没有可用的 ASan，未能以 sanitizer 复现）。`Signal::IsArrayValue()` 对超大位宽还会 `memcpy` 越界（`RawToByteArray`）。
   - 同时库不检查信号重叠、标准帧 ID 是否超过 11 bit、DLC 是否合法等。上层若要给“定义无效 → `×`”的语义，必须实现自己的 DBC 定义校验，并在调用库前保证信号位域落在实际 payload/声明长度内。

4. **mux 非活动分支残留**
   - `Message::ParseMessage()`（`src/message.cpp:53-131`）先解析所有非 mux 信号，再只对当前 selector 匹配的 `mN` 分支调用 `ParseMessage`；未匹配分支的 `channel_value_` 与 `Valid()` 不会清空。
   - 用同一 `Message` 连续解码 mux 0、1、2 帧：mux=2 时 `MuxA`（旧值 17）和 `MuxB`（旧值 13090）仍是 `Valid()==true`，且 `SampleCounter()` 未增加。语料比对中出现 133 帧、1,043 个这类“多出的非活动信号”。
   - 结论：实时信号监视必须由上层记录每帧实际被解析的信号（例如比较前后 `SampleCounter()`，或自行按 selector 计算活动分支），不能只看 `IsValid()`。

5. **范围、枚举与 `Valid()` 的耦合**
   - 物理值超出 DBC min/max 时 `Signal::ParseMessage` 置 `out_of_range=true` 并最终把 `valid=false`（`src/signal.cpp:104-112,147-152`）；`EngValue(double)` 此时返回 false 但 `SignalValue` 中仍有正确数值。
   - 上层应使用 `IsOutOfRange()` 作为警告、继续展示数值；不要把 `IsValid()==false` 直接等同于结构失败。
   - 缩放枚举的字符串接口返回枚举标签的 bug（见 3.1）意味着应自行按物理值格式化，并在 `IsEnumerate()` 时再使用 `EnumList()`/`GetEnumString()`。

6. **库不提供 checksum/CRC 语义**：符合预期，DBC 本身通常不定义校验算法；V2 不应借库能力宣称已验证 CRC/校验和。

7. **性能/索引**：`Network::GetMessageByCanId()` 是 `std::find_if` 线性查找（`src/network.cpp:69-77`），不符合“每帧按 ID 索引、不能扫所有定义”的设计；`Network::GetMessage(ident)` 是 `std::map` 查找（O(log n)），上层按 `(id, ext)` 建 `unordered_map` 更合适。解析耗时本身不高（见第 1 节）。

## 4. 许可证与依赖

- 仓库根 `LICENSE`：MIT（Copyright 2021 Ingemar Hedvall）。核心 C++ 源码为 MIT。
- 生成的 `src/dbcparser.cpp` 头部为 GNU Bison 生成代码，带 **GPLv3 及 Bison 特殊例外**（允许将包含 parser skeleton 的较大作品按自选条款分发）；`src/dbcflexer.cpp` 为 Flex 生成；`src/FlexLexer.h` 为 BSD 风格许可（含 California 大学版权声明）。
- `vcpkg.json` 显示核心库无依赖；Boost/Expat/wxWidgets 仅在 `tests`/`tools` feature 中。核心源码未发现 Boost 头文件或平台专属代码。
- 仓库的 `LICENSE-3RD-PARTY.md` 正文写的是 Report Server 项目的依赖清单（Boost、Expat、WinFlexBison、wxWidgets 等），与当前核心库实际依赖并不一致；其中列出的 WinFlexBison 为 “BSD AND GPLv3+”。若 vendoring，需要保留 Bison/Flex 相关版权与例外声明，并按需做法务确认；MIT 本身不构成障碍。
- GitHub API（2026-12-29）：21 stars、6 open issues、6 forks，最近 push 2026-11-27。维护活跃度一般，但对一个第三方解析库而言不是决定性因素。

## 5. 对 V2 设计的映射

| V2 需求 | dbclib 能否直接提供 | 需要的上层工作 |
| --- | --- | --- |
| 解析 + 报文/信号定义、注释、基础属性 | 部分 | 自建定义校验；识别 0 报文；捕获解析错误；处理未支持语法诊断 |
| CAN ID + 标准/扩展格式匹配 | 否（内置查找忽略格式） | 自建 `(CanId, IsExtended)` 索引并直接调用 `Message` API |
| Intel/Motorola、有符号、scale/offset、64-bit | 是 | 无（已验证） |
| 枚举、未知枚举 | 是（数值）；字符串需注意缩放枚举 | 自行格式化；未知枚举保留数值与提示 |
| 基础 mux | 解析/数值是 | 上层按当前帧活动分支过滤，避免旧值残留 |
| 扩展 mux (`SG_MUL_VAL_`) | 否（解析失败） | 若承诺则需改库/自研；建议首版不承诺 |
| CAN-FD > 8 字节 | 是（DLC ≤ 64） | 长度校验由上层做 |
| float32 / double | 是 | 需校验位宽；16-bit half float 不支持，应标警告 |
| 短 payload `×` / 长 payload `!` | 否 | 全部由上层在调用前后判断 |
| 定义无效 `×` | 否 | 上层校验位域/DLC/重叠/ID 宽度 |
| 越界值/未知枚举不误报失败 | 需注意 `Valid()` 语义 | 用 `IsOutOfRange()` 与原始值；`Valid()` 不可直接当结构结果 |
| 文件级 warnings / 部分加载 | 否（仅单个错误字符串） | 若需要需改库/自研，或有意识地首版只做 all-or-nothing |
| 原子切换、失败保留旧 DBC | 库会破坏旧对象 | 每次在新 `DbcFile` 上解析，成功且定义有效后再交换 |
| 不崩溃的恶意/坏文件处理 | 否（空/垃圾/UTF-16 崩溃） | 必须 fork 修补或自研 |

## 6. 建议与后续

1. **当前不将 dbclib 写进 `.pro`/CI，不锁定版本。** 报告结论是“不通过现状门槛”，不等于永久否决。
2. 若希望继续采用 dbclib，最小补丁集至少包括：
   - MinGW 8.1 兼容（`strtod` 替换浮点 `from_chars`，或统一升级 CI 工具链——后者影响整个项目，不建议仅为 DBC 改）；
   - `ParseFile()` 对 null `Network` 的保护，阻止空/垃圾/UTF-16 文件崩溃；
   - 位提取/数组/浮点读取的长度检查，或上层严格前置校验并永不把越界定义送进库；
   - （可选）按 `(CanId, IsExtended)` 查找、活动 mux 清空、诊断列表等更彻底的改动。
   同时需要一个上层 wrapper 负责索引、长度、活动 mux、范围/枚举格式化与原子切换；并在项目 Windows MinGW 8.1 + Linux GCC 5.15.2 CI 上跑通 qmake 构建与本报告向量回归。
3. 若不愿维护 fork：按设计“自研范围有限解析器”更符合现状。PoC 已沉淀出 `core_vectors.dbc`、`id_collision.dbc`、`out_of_range.dbc`、`only_ext.dbc` 及恶意文件用例，可直接迁入仓库的 fixtures/回归测试；此路线需要自研的仅是常用 DBC 子集解析器 + 显式诊断，工作量可控，也天然满足四态与帧格式匹配。
4. 无论采用哪条路线，若后续补做验证，至少需要在项目 Ubuntu CI 上实际编译链接一次，并用 ASan/UBSan 跑短 payload、越界信号位域、空/垃圾/多编码文件回归。

## 7. 复现与 PoC 资产（本机，`build/dbclib-poc/`，gitignored）

- `probe.cpp` / `probe.exe`：自建 C++17 CLI，模式 `parse`、`batch`、`lookup`、`reuse`，直接链接 dbclib 静态库。
- `fixtures/`：手工 DBC（core_vectors、id_collision、only_ext、out_of_range）与 `fixtures/malformed/`（empty、garbage、UTF-16、部分解析、短信号、零长信号等）。
- `run_parse.py`：遍历样本集，分别调用 `probe parse` 与 cantools，输出 `results/parse.tsv`。
- `run_vectors.py`：已知向量与边界断言，输出 `results/vectors.log`、`results/vectors_batch.tsv`。
- `run_corpus_decode.py`：14,443 帧语料盲测，输出 `results/corpus_decode_summary.txt`、`results/corpus_decode_batch.tsv`、`results/corpus_decode_out.tsv`。
- `samples/`：sparse clone 的 cantools（`3e045cd`）、canmatrix（`b13601a`）、opendbc（`6c49ee2`）样本与各自的 DBC 源。
- `dbclib-mingw810/`：用于 8.1 构建验证的临时补丁副本（仅替换浮点 `from_chars`）；PoC 阶段 `libs/dbclib/` 保持上游，后续在其上建立了维护分支（见第 8 节）。
- 运行环境要求：MinGW 13.1 的 bin 目录在 `probe.exe` 运行时的 PATH 中（或使用 `qmake-build/qmake_probe.exe` + MinGW 8.1 PATH）；cantools 来自 `pylibs/`，其 wheel 是 PoC 临时下载，不属于项目依赖。

复现命令示例（PowerShell，在仓库根目录）：

```powershell
# 1) 构建（MinGW 13.1）
cmake -S libs/dbclib -B build/dbclib-poc/build-mingw1310 -G "MinGW Makefiles" `
  -DCMAKE_BUILD_TYPE=Release -DDBC_TEST=OFF -DDBC_TOOLS=OFF -DDBC_PYTHON=OFF
cmake --build build/dbclib-poc/build-mingw1310 -j 4
g++ -std=c++17 -O2 -Ilibs/dbclib/include build/dbclib-poc/probe.cpp `
  build/dbclib-poc/build-mingw1310/libdbc.a -o build/dbclib-poc/probe.exe

# 2) 解析覆盖（需已将 MinGW 13.1/bin 加入 PATH，PYTHONPATH 指向 PoC 的 pylibs）
python build/dbclib-poc/run_parse.py
python build/dbclib-poc/run_vectors.py
python build/dbclib-poc/run_corpus_decode.py
```

（原始 PoC 脚本中的样本路径与工具链路径为本机绝对/相对位置，迁移到其他机器时需调整 `PATH` 与 `pylibs` 来源。）

## 8. 后续决策：维护 fork（2026-12-29）

PoC 之后决定不直接依赖上游，而是维护一个固定基线的 fork：

- Fork：<https://github.com/greyskysoul/dbclib>
- 维护分支：`qcananalyzer-v2`（<https://github.com/greyskysoul/dbclib/tree/qcananalyzer-v2>）
- 基线：上游 `8c111ecedf4e5919d66545281374a82fc36447d0`（2026-11-27）
- 保修补丁提交：
  - `5f4c615` `fix: use strtod for double lexing on MinGW 8.1`（`src/dbcflexer.l` 与生成的 `src/dbcflexer.cpp` 同步替换浮点 `std::from_chars`）
  - `c255613` `fix: avoid null network dereference on empty DBC files`（`src/dbcfile.cpp`：空/无内容 DBC 返回失败并给出 `LastError`，不再解引用空 `Network`）

补齐后回归（MinGW 8.1，静态库 `libdbc.a` + `probe810.exe`）：

- 维护分支可用 Qt 5.15.2 的 MinGW 8.1 正常构建；
- `empty.dbc`、`garbage.dbc`、UTF-16LE 文件不再崩溃，均返回解析失败；`version_only.dbc` 仍为解析成功但 0 报文（由上层按“无可用定义”处理）；
- 已知向量批处理输出与 MinGW 13.1 基线输出逐字节一致；
- 156 个开源 DBC 解析结果与 PoC 基线一致：135 成功 / 21 失败，0 回归、0 崩溃。

已通过 git submodule 接入 `libs/dbclib`，并在 qmake 工程中直接编译 dbclib 源码（`.pro` 已接入，固定提交 `c255613`）。应用侧包装层（`dbc/dbcdatabase`）已完成：使用全新 `DbcFile` 加载、自建 `(CAN ID, 标准/扩展格式)` 索引、校验 payload 与信号位域、由上层提取位值并处理 mux 活动分支（不再使用库内 signal 当前值缓存）、四态诊断以及原子切换/失败保留旧库策略；相关已知向量与生命周期回归见 `tests/dbc_core_test` 和 `tests/session_dbc_test`。仍待完成：Linux/GCC CI 实测、更大真实 DBC 语料回归，以及信号监视 UI 与导航（阶段 5）。
