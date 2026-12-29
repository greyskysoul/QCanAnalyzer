<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="en_US">
<context>
    <name>CanConnection</name>
    <message>
        <location filename="can/canconnection.cpp" line="+60"/>
        <source>未配置 CAN 适配器</source>
        <translation>No CAN adapter configured</translation>
    </message>
    <message>
        <location line="+16"/>
        <source>打开 CAN 设备失败 (通道 %1)</source>
        <translation>Failed to open CAN device (channel %1)</translation>
    </message>
    <message>
        <location line="+27"/>
        <source>CAN 连接未打开</source>
        <translation>CAN connection is not open</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>发送 CAN 帧失败</source>
        <translation>Failed to send CAN frame</translation>
    </message>
    <message>
        <location line="+52"/>
        <source>CAN 设备已断开</source>
        <translation>CAN device disconnected</translation>
    </message>
</context>
<context>
    <name>CanConnectionManager</name>
    <message>
        <location filename="can/canconnectionmanager.cpp" line="+27"/>
        <source>订阅者为空</source>
        <translation>Subscriber is empty</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>无效的 CAN endpoint</source>
        <translation>Invalid CAN endpoint</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>该 CAN endpoint 已以不同参数打开，不能静默改写共享连接配置</source>
        <translation>This CAN endpoint is already open with different parameters; shared connection settings cannot be changed silently.</translation>
    </message>
    <message>
        <location line="+16"/>
        <source>未提供 CAN 适配器工厂</source>
        <translation>No CAN adapter factory provided</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>无法创建 CAN 适配器</source>
        <translation>Failed to create CAN adapter</translation>
    </message>
    <message>
        <location line="-15"/>
        <location line="+25"/>
        <source>打开 CAN 设备失败</source>
        <translation>Failed to open CAN device</translation>
    </message>
</context>
<context>
    <name>CanManager</name>
    <message>
        <location filename="can/canmanager.cpp" line="+133"/>
        <source>未知适配器 (%1)</source>
        <translation>Unknown adapter (%1)</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>%1 · %2（通道 %3）</source>
        <translation>%1 · %2 (channel %3)</translation>
    </message>
    <message>
        <location line="+63"/>
        <source>%1 视图 %2</source>
        <translation>%1 view %2</translation>
    </message>
    <message>
        <location line="+24"/>
        <source>该设备已由其他视图使用不同的连接参数，请先关闭该设备的全部视图后再重新创建</source>
        <translation>This device is used by other views with different connection parameters. Close all views for this device before creating it again.</translation>
    </message>
</context>
<context>
    <name>CanSessionWidget</name>
    <message>
        <location filename="ui/cansessionwidget.ui" line="+14"/>
        <source>CAN Session</source>
        <translation>CAN Session</translation>
    </message>
    <message>
        <location line="+26"/>
        <source>设备:</source>
        <translation>Device:</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>—</source>
        <translation>—</translation>
    </message>
    <message>
        <location line="+7"/>
        <location filename="ui/cansessionwidget.cpp" line="+1906"/>
        <source>波特率:</source>
        <translation>Baud Rate:</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>数据域:</source>
        <translation>Data Field:</translation>
    </message>
    <message>
        <location line="+13"/>
        <source>CAN-FD</source>
        <translation>CAN-FD</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>连接</source>
        <translation>Connect</translation>
    </message>
    <message>
        <location line="+13"/>
        <location filename="ui/cansessionwidget.cpp" line="-1314"/>
        <source>未连接</source>
        <translation>Disconnected</translation>
    </message>
    <message>
        <location line="+16"/>
        <location line="+820"/>
        <source>报文</source>
        <translation>Messages</translation>
    </message>
    <message>
        <location line="-799"/>
        <source>通道接收使能</source>
        <translation>Channel Rx Enable</translation>
    </message>
    <message>
        <location line="+16"/>
        <source>帧过滤</source>
        <translation>Frame Filter</translation>
    </message>
    <message>
        <location line="+15"/>
        <source>关闭过滤器，所有报文直接通过</source>
        <translation>Disable filter, all messages pass through</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>不过滤</source>
        <translation>No Filter</translation>
    </message>
    <message>
        <location line="+23"/>
        <location line="+198"/>
        <source>ID:</source>
        <translation>ID:</translation>
    </message>
    <message>
        <location line="-185"/>
        <source>默认十六进制，无需 0x 前缀。
格式1: 123 → 精确匹配 ID=0x123
格式2: 123-FF0 → ID-Mask, 匹配 (id &amp; 0xFF0) == 0x123
  例: 123-FF0 匹配 0x123~0x12F
  例: 123-FFF 匹配 0x023, 0x123, 0x223...
多个条件用逗号分隔</source>
        <translation>Default hex, no 0x prefix needed.
Format 1: 123 → exact match ID=0x123
Format 2: 123-FF0 → ID-Mask, match (id &amp; 0xFF0) == 0x123
  e.g.: 123-FF0 matches 0x123~0x12F
  e.g.: 123-FFF matches 0x023, 0x123, 0x223...
Multiple conditions separated by comma</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>如: 123, 123-FF0 (留空不过滤)</source>
        <translation>e.g.: 123, 123-FF0 (empty=no filter)</translation>
    </message>
    <message>
        <location line="+17"/>
        <source>报文显示</source>
        <translation>Message Display</translation>
    </message>
    <message>
        <location line="+22"/>
        <location line="+662"/>
        <source>时间</source>
        <translation>Time</translation>
    </message>
    <message>
        <location line="-657"/>
        <location line="+662"/>
        <source>方向</source>
        <translation>Dir</translation>
    </message>
    <message>
        <location line="-657"/>
        <location line="+662"/>
        <source>ID</source>
        <translation>ID</translation>
    </message>
    <message>
        <location line="-657"/>
        <location line="+302"/>
        <source>DBC</source>
        <translation>DBC</translation>
    </message>
    <message>
        <location line="-297"/>
        <source>通道</source>
        <translation>Channel</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>类型</source>
        <translation>Type</translation>
    </message>
    <message>
        <location line="+5"/>
        <location line="+657"/>
        <source>DLC</source>
        <translation>DLC</translation>
    </message>
    <message>
        <location line="-652"/>
        <location line="+657"/>
        <source>数据</source>
        <translation>Data</translation>
    </message>
    <message>
        <location line="-647"/>
        <source>Rx: 0</source>
        <translation>Rx: 0</translation>
    </message>
    <message>
        <location line="+20"/>
        <source>自动滚动</source>
        <translation>Auto Scroll</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>保存</source>
        <translation>Save</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>清除</source>
        <translation>Clear</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>发送报文</source>
        <translation>Send Message</translation>
    </message>
    <message>
        <location line="+14"/>
        <source>数据(Hex):</source>
        <translation>Data(Hex):</translation>
    </message>
    <message>
        <location line="+39"/>
        <source>0x123</source>
        <translation>0x123</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>类型:</source>
        <translation>Type:</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>DLC:</source>
        <translation>DLC:</translation>
    </message>
    <message>
        <location line="+27"/>
        <source>发送通道:</source>
        <translation>Send Channel:</translation>
    </message>
    <message>
        <location line="+23"/>
        <source>帧间隔:</source>
        <translation>Frame Interval:</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>单次</source>
        <translation>Single</translation>
    </message>
    <message>
        <location line="+3"/>
        <location filename="ui/cansessionwidget.cpp" line="-382"/>
        <location line="+554"/>
        <source> ms</source>
        <translation> ms</translation>
    </message>
    <message>
        <location line="+16"/>
        <source>帧数:</source>
        <translation>Frame Count:</translation>
    </message>
    <message>
        <location line="+50"/>
        <location filename="ui/cansessionwidget.cpp" line="-38"/>
        <source>发送</source>
        <translation>Send</translation>
    </message>
    <message>
        <location line="+55"/>
        <source>DBC 文件:</source>
        <translation>DBC file:</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>未选择文件</source>
        <translation>No file selected</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>选择文件…</source>
        <translation>Choose File…</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>重新加载</source>
        <translation>Reload</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>卸载</source>
        <translation>Unload</translation>
    </message>
    <message>
        <location line="+9"/>
        <location filename="ui/cansessionwidget.cpp" line="+223"/>
        <source>未加载 DBC</source>
        <translation>No DBC loaded</translation>
    </message>
    <message>
        <location line="+30"/>
        <source>尚未加载 DBC</source>
        <translation>No DBC loaded yet</translation>
    </message>
    <message>
        <location line="+47"/>
        <location filename="ui/cansessionwidget.cpp" line="+99"/>
        <source>文件级诊断</source>
        <translation>File Diagnostics</translation>
    </message>
    <message>
        <location line="+65"/>
        <source>搜索:</source>
        <translation>Search:</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>报文 ID / 报文名 / 信号名</source>
        <translation>Message ID / message name / signal name</translation>
    </message>
    <message>
        <location line="+34"/>
        <source>报文 ID</source>
        <translation>Message ID</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>当前值</source>
        <translation>Current Value</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>单位</source>
        <translation>Unit</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>最近更新</source>
        <translation>Last Update</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>原始值 / 枚举</source>
        <translation>Raw Value / Enum</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>状态</source>
        <translation>State</translation>
    </message>
    <message>
        <location line="+26"/>
        <source>历史消息</source>
        <translation>History</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>0 / 5000 条</source>
        <translation>0 / 5000 rows</translation>
    </message>
    <message>
        <location line="+53"/>
        <source>解析</source>
        <translation>Decode</translation>
    </message>
    <message>
        <source>报文 / 信号定义</source>
        <translation type="vanished">Message / Signal Definitions</translation>
    </message>
    <message>
        <location line="-116"/>
        <source>名称</source>
        <translation>Name</translation>
    </message>
    <message>
        <source>ID / 位定义</source>
        <translation type="vanished">ID / Bit Layout</translation>
    </message>
    <message>
        <source>说明</source>
        <translation type="vanished">Details</translation>
    </message>
    <message>
        <location filename="ui/cansessionwidget.cpp" line="-503"/>
        <source>⚠ %1</source>
        <translation>⚠ %1</translation>
    </message>
    <message>
        <location line="-371"/>
        <location line="+584"/>
        <source>标准数据帧</source>
        <translation>Standard Data Frame</translation>
    </message>
    <message>
        <location line="-583"/>
        <location line="+584"/>
        <source>扩展数据帧</source>
        <translation>Extended Data Frame</translation>
    </message>
    <message>
        <location line="-583"/>
        <location line="+584"/>
        <source>远程帧</source>
        <translation>Remote Frame</translation>
    </message>
    <message>
        <location line="-551"/>
        <location line="+554"/>
        <source>最快</source>
        <translation>Fastest</translation>
    </message>
    <message>
        <location line="-436"/>
        <location line="+442"/>
        <source>SocketCAN (请用 ip link 命令设置波特率)</source>
        <translation>SocketCAN (use ip link to set baud rate)</translation>
    </message>
    <message>
        <location line="-365"/>
        <source>没有可重新加载的 DBC 文件</source>
        <translation>There is no DBC file to reload.</translation>
    </message>
    <message>
        <location line="+118"/>
        <location line="+91"/>
        <source>CH%1</source>
        <translation>CH%1</translation>
    </message>
    <message>
        <location line="-59"/>
        <location line="+227"/>
        <source>⚠ 设备已断开</source>
        <translation>⚠ Device Disconnected</translation>
    </message>
    <message>
        <location line="-194"/>
        <source>● 已连接</source>
        <translation>● Connected</translation>
    </message>
    <message>
        <location line="+280"/>
        <source>选择 DBC 文件</source>
        <translation>Select DBC File</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>DBC 文件 (*.dbc);;所有文件 (*)</source>
        <translation>DBC Files (*.dbc);;All Files (*)</translation>
    </message>
    <message>
        <location line="+6"/>
        <location line="+12"/>
        <location line="+52"/>
        <source>DBC 加载失败</source>
        <translation>Failed to Load DBC</translation>
    </message>
    <message>
        <location line="-63"/>
        <source>无法启用该 DBC 文件：
%1

%2</source>
        <oldsource>无法启用该 DBC 文件：
%1</oldsource>
        <translation>Unable to activate this DBC file:
%1

%2</translation>
    </message>
    <message>
        <location line="+2"/>
        <location line="+12"/>
        <location line="+55"/>
        <source>未知错误</source>
        <translation>Unknown error</translation>
    </message>
    <message>
        <location line="+55"/>
        <location line="+336"/>
        <source>%1 个信号</source>
        <translation>%1 signals</translation>
    </message>
    <message>
        <location line="-287"/>
        <source>文件级诊断 (%1)</source>
        <translation>File Diagnostics (%1)</translation>
    </message>
    <message>
        <location line="+138"/>
        <location line="+1"/>
        <source>未收到</source>
        <translation>Not Received</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>陈旧</source>
        <translation>Stale</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>实时</source>
        <translation>Live</translation>
    </message>
    <message>
        <location line="+2"/>
        <source> · 超范围</source>
        <translation> · Out of range</translation>
    </message>
    <message>
        <location line="+2"/>
        <location line="+5"/>
        <source> · 未定义枚举</source>
        <translation> · Undefined enum</translation>
    </message>
    <message>
        <location line="-4"/>
        <source>原始 %1</source>
        <translation>Raw %1</translation>
    </message>
    <message>
        <location line="+2"/>
        <source> · %1</source>
        <translation> · %1</translation>
    </message>
    <message>
        <location line="+31"/>
        <source>尚未收到可解出该信号的报文</source>
        <translation>No message that decodes this signal has been received yet</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>超过 2 秒未更新（陈旧）
最近更新：%1</source>
        <translation>No update for more than 2 seconds (stale)
Last update: %1</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>最近更新：%1</source>
        <translation>Last update: %1</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>信号 %1 当前值 %2 %3，状态 %4</source>
        <translation>Signal %1 current value %2 %3, state %4</translation>
    </message>
    <message>
        <location line="+67"/>
        <source>显示 %1 / %2 个信号，已收到 %3 个</source>
        <translation>Showing %1 / %2 signals, %3 received</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>共 %1 个信号，已收到 %2 个</source>
        <translation>%1 signals total, %2 received</translation>
    </message>
    <message>
        <location line="+39"/>
        <source>%1 / %2 条</source>
        <translation>%1 / %2 rows</translation>
    </message>
    <message>
        <source>无法重新加载 DBC 文件：
%1</source>
        <translation type="vanished">Unable to reload the DBC file:
%1</translation>
    </message>
    <message>
        <location line="-464"/>
        <source>无法重新加载 DBC 文件：
%1

%2</source>
        <translation>Unable to reload the DBC file:
%1

%2</translation>
    </message>
    <message>
        <location line="+18"/>
        <source>已加载 %1 个报文、%2 个信号</source>
        <translation>Loaded %1 messages and %2 signals</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>，%1 条文件级警告</source>
        <translation>, %1 file-level warnings</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>无文件级诊断</source>
        <translation>No file-level diagnostics</translation>
    </message>
    <message>
        <location line="+24"/>
        <source>无法加载 DBC：
%1

请重新选择 .dbc 文件，或点击“重新加载”重试；raw 页面仍可正常使用。</source>
        <translation>Unable to load DBC:
%1

Choose another .dbc file or click &quot;Reload&quot; to retry. Raw traffic continues to work.</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>尚未加载 DBC

选择 .dbc 文件后可查看定义与文件级诊断；raw 收发不受影响。</source>
        <translation>No DBC loaded yet

Choose a .dbc file to view definitions and file-level diagnostics. Raw RX/TX is unaffected.</translation>
    </message>
    <message>
        <location line="+40"/>
        <location line="+337"/>
        <source>0x%1 · %2</source>
        <translation>0x%1 · %2</translation>
    </message>
    <message>
        <location line="-337"/>
        <location line="+337"/>
        <source>扩展帧</source>
        <translation>Extended</translation>
    </message>
    <message>
        <location line="-336"/>
        <location line="+337"/>
        <source>标准帧</source>
        <translation>Standard</translation>
    </message>
    <message>
        <source>%1 字节 · %2 个信号</source>
        <translation type="vanished">%1 bytes · %2 signals</translation>
    </message>
    <message>
        <source> · 定义无效</source>
        <translation type="vanished"> · Invalid definition</translation>
    </message>
    <message>
        <source>%1|%2 @%3</source>
        <translation type="vanished">%1|%2 @%3</translation>
    </message>
    <message>
        <source>Intel 小端</source>
        <translation type="vanished">Intel little-endian</translation>
    </message>
    <message>
        <source>Motorola 大端</source>
        <translation type="vanished">Motorola big-endian</translation>
    </message>
    <message>
        <source>有符号整数</source>
        <translation type="vanished">Signed integer</translation>
    </message>
    <message>
        <source>无符号整数</source>
        <translation type="vanished">Unsigned integer</translation>
    </message>
    <message>
        <source> · 复用选择器</source>
        <translation type="vanished"> · Multiplexor</translation>
    </message>
    <message>
        <source> · m%1 分支</source>
        <translation type="vanished"> · m%1 branch</translation>
    </message>
    <message>
        <source> · 扩展复用（不支持）</source>
        <translation type="vanished"> · Extended multiplexing (unsupported)</translation>
    </message>
    <message>
        <source>%1 · 比例 %2 · 偏移 %3</source>
        <translation type="vanished">%1 · scale %2 · offset %3</translation>
    </message>
    <message>
        <source> · 单位 %1</source>
        <translation type="vanished"> · unit %1</translation>
    </message>
    <message>
        <source> · 枚举 %1 项</source>
        <translation type="vanished"> · %1 enumeration entries</translation>
    </message>
    <message>
        <location line="+100"/>
        <location line="+174"/>
        <source>无匹配的 DBC 报文定义</source>
        <translation>No matching DBC message definition</translation>
    </message>
    <message>
        <location line="-173"/>
        <location line="+174"/>
        <source>DBC 结构解码成功</source>
        <translation>DBC structural decode succeeded</translation>
    </message>
    <message>
        <location line="-173"/>
        <location line="+174"/>
        <source>DBC 部分解析或存在警告</source>
        <translation>DBC partially decoded or has warnings</translation>
    </message>
    <message>
        <location line="-173"/>
        <location line="+174"/>
        <source>DBC 结构解码失败</source>
        <translation>DBC structural decode failed</translation>
    </message>
    <message>
        <location line="-169"/>
        <location line="+174"/>
        <source>
报文：%1</source>
        <translation>
Message: %1</translation>
    </message>
    <message>
        <location line="-165"/>
        <location line="+174"/>
        <source>DBC 解析状态：%1 %2</source>
        <translation>DBC decode status: %1 %2</translation>
    </message>
    <message>
        <source>断开</source>
        <translation type="vanished">Disconnect</translation>
    </message>
    <message>
        <location line="-1008"/>
        <source>通道 %1</source>
        <translation>Channel %1</translation>
    </message>
    <message>
        <location line="+111"/>
        <source>停止</source>
        <translation>Stop</translation>
    </message>
    <message>
        <location line="+51"/>
        <location line="+1129"/>
        <source>仲裁域:</source>
        <translation>Arbitration:</translation>
    </message>
    <message>
        <location line="-1093"/>
        <source>保存 CAN 报文</source>
        <translation>Save CAN Messages</translation>
    </message>
    <message>
        <source>时间,方向,ID,通道,类型,DLC,数据</source>
        <translation type="vanished">Time,Direction,ID,Channel,Type,DLC,Data</translation>
    </message>
    <message>
        <location line="+1045"/>
        <source>Rx: %1  |  Tx: %2</source>
        <translation>Rx: %1  |  Tx: %2</translation>
    </message>
</context>
<context>
    <name>DbcDatabase</name>
    <message>
        <location filename="dbc/dbcdatabase.cpp" line="+94"/>
        <source>信号 %1 的位宽无效</source>
        <translation>Signal %1 has an invalid bit length</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>信号 %1 的位域超出报文定义长度</source>
        <translation>Signal %1 bit range exceeds the message definition length</translation>
    </message>
    <message>
        <location line="+3"/>
        <location line="+548"/>
        <source>信号 %1 使用扩展复用，当前版本不支持</source>
        <translation>Signal %1 uses extended multiplexing, which is unsupported in this version</translation>
    </message>
    <message>
        <location line="-546"/>
        <source>信号 %1 作为复用选择器，但数据类型不受支持</source>
        <translation>Signal %1 is a multiplexor but its data type is unsupported</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>信号 %1 的位宽/数据类型组合不受支持（位宽 %2）</source>
        <translation>Signal %1 has an unsupported bit length/type combination (bit length %2)</translation>
    </message>
    <message>
        <location line="+49"/>
        <source>；</source>
        <translation>; </translation>
    </message>
    <message>
        <location line="+109"/>
        <source>信号 %1 使用了未定义枚举值（保留数值）</source>
        <translation>Signal %1 uses an undefined enumeration value (numeric value retained)</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>信号 %1 超出物理范围 [%2, %3]（当前值 %4）</source>
        <translation>Signal %1 is outside physical range [%2, %3] (current value %4)</translation>
    </message>
    <message>
        <location line="+70"/>
        <source>未选择 DBC 文件</source>
        <translation>No DBC file selected</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>DBC 文件不存在：%1</source>
        <translation>DBC file does not exist: %1</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>无法读取 DBC 文件：%1（%2）</source>
        <translation>Unable to read DBC file: %1 (%2)</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>DBC 文件为空：%1</source>
        <translation>DBC file is empty: %1</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>DBC 文件包含 NUL 字节或使用 UTF-16 编码，当前不支持：%1</source>
        <translation>DBC file contains NUL bytes or uses UTF-16 encoding, which is unsupported: %1</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>文件中未找到 BO_ 报文定义：%1</source>
        <translation>No BO_ message definitions found in file: %1</translation>
    </message>
    <message>
        <location line="+17"/>
        <source>DBC 解析器异常：%1</source>
        <translation>DBC parser exception: %1</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>DBC 解析器发生未知异常</source>
        <translation>Unknown DBC parser exception</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>DBC 解析失败，且未得到可用定义：%1</source>
        <translation>DBC parse failed and produced no usable definitions: %1</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>DBC 解析失败：%1</source>
        <translation>DBC parse failed: %1</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>DBC 文件未完整解析，仅启用已成功读取的定义</source>
        <translation>DBC file was not fully parsed; only successfully read definitions are enabled</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>DBC 文件未完整解析，仅启用已成功读取的定义：%1</source>
        <translation>DBC file was not fully parsed; only successfully read definitions are enabled: %1</translation>
    </message>
    <message>
        <location line="+21"/>
        <source>报文名为空</source>
        <translation>Message name is empty</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>扩展帧 ID 超出 29 位范围</source>
        <translation>Extended frame ID exceeds the 29-bit range</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>标准帧 ID 超出 11 位范围</source>
        <translation>Standard frame ID exceeds the 11-bit range</translation>
    </message>
    <message>
        <location line="+3"/>
        <location line="+177"/>
        <source>报文长度 %1 超过 CAN-FD 最大 64 字节</source>
        <translation>Message length %1 exceeds the CAN-FD maximum of 64 bytes</translation>
    </message>
    <message>
        <location line="-172"/>
        <location line="+112"/>
        <source>报文 %1（ID 0x%2）：%3</source>
        <translation>Message %1 (ID 0x%2): %3</translation>
    </message>
    <message>
        <location line="-111"/>
        <source>(未命名)</source>
        <translation>(unnamed)</translation>
    </message>
    <message>
        <location line="+59"/>
        <source>报文 %1：%2</source>
        <translation>Message %1: %2</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>报文 %1 含复用信号但缺少复用选择器定义</source>
        <translation>Message %1 contains multiplexed signals but has no multiplexor definition</translation>
    </message>
    <message>
        <location line="+17"/>
        <location line="+38"/>
        <source>DBC 中没有可用的报文定义：%1</source>
        <translation>DBC contains no usable message definitions: %1</translation>
    </message>
    <message>
        <location line="-16"/>
        <location line="+53"/>
        <source>同一 CAN ID 与帧格式存在重复的报文定义</source>
        <translation>Duplicate message definitions for the same CAN ID and frame format</translation>
    </message>
    <message>
        <location line="+19"/>
        <source>payload 短于 DBC 定义：收到 %1 字节，定义 %2 字节</source>
        <translation>Payload is shorter than the DBC definition: received %1 bytes, defined %2 bytes</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>payload 长于 DBC 定义：收到 %1 字节，定义 %2 字节，仅解析定义范围</source>
        <translation>Payload is longer than the DBC definition: received %1 bytes, defined %2 bytes; only the defined range is decoded</translation>
    </message>
    <message>
        <location line="+58"/>
        <source>报文含复用信号但缺少复用选择器定义</source>
        <translation>Message contains multiplexed signals but has no multiplexor definition</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>复用选择器 %1 不是整数类型，复用的信号未解析</source>
        <translation>Multiplexor %1 is not an integer type; multiplexed signals were not decoded</translation>
    </message>
</context>
<context>
    <name>EndpointResolutionDialog</name>
    <message>
        <location filename="ui/endpointresolutiondialog.cpp" line="+20"/>
        <source>端点替换</source>
        <translation>Endpoint Replacement</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>以下保存的 endpoint 当前不可用。请为每个端点选择替换为当前可用的 endpoint，或跳过恢复对应会话：</source>
        <translation>The following saved endpoints are currently unavailable. For each endpoint, choose a currently available replacement or skip restoring its sessions:</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>当前没有检测到可用的 endpoint，只能跳过恢复这些会话。</source>
        <translation>No available endpoints were detected; the affected sessions can only be skipped.</translation>
    </message>
    <message>
        <location line="+15"/>
        <source>受影响会话：%1</source>
        <translation>Affected sessions: %1</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>、</source>
        <translation>, </translation>
    </message>
    <message>
        <location line="+7"/>
        <source>跳过恢复这些会话</source>
        <translation>Skip restoring these sessions</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>应用</source>
        <translation>Apply</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>取消</source>
        <translation>Cancel</translation>
    </message>
</context>
<context>
    <name>FrameSignalDialog</name>
    <message>
        <location filename="ui/framesignaldialog.cpp" line="+25"/>
        <source>帧信号详情</source>
        <translation>Frame Signal Details</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>帧信号详情 - %1</source>
        <translation>Frame Signal Details - %1</translation>
    </message>
    <message>
        <location line="+31"/>
        <source>报文 %1 · ID %2 · %3 · DBC 状态 %4 %5 · 解出信号 %6 个</source>
        <translation>Message %1 · ID %2 · %3 · DBC status %4 %5 · %6 signals decoded</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>ID %1 · %2 · DBC 状态 %3 %4 · 未匹配到报文定义</source>
        <translation>ID %1 · %2 · DBC status %3 %4 · no matching message definition</translation>
    </message>
    <message>
        <location line="+26"/>
        <source>信号</source>
        <translation>Signal</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>物理值</source>
        <translation>Physical Value</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>单位</source>
        <translation>Unit</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>枚举</source>
        <translation>Enum</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>原始值</source>
        <translation>Raw Value</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>位定义</source>
        <translation>Bit Definition</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>说明</source>
        <translation>Notes</translation>
    </message>
    <message>
        <location line="+22"/>
        <source>该帧没有成功解出的信号。
DBC 状态：%1 %2</source>
        <translation>No signals were successfully decoded for this frame.
DBC status: %1 %2</translation>
    </message>
    <message>
        <location line="+13"/>
        <source>CAN 帧原始信息</source>
        <translation>Raw CAN Frame Info</translation>
    </message>
    <message>
        <location line="+43"/>
        <source>未定义枚举</source>
        <translation>Undefined enum</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>%1|%2 @%3</source>
        <translation>%1|%2 @%3</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>Intel 小端</source>
        <translation>Intel little-endian</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Motorola 大端</source>
        <translation>Motorola big-endian</translation>
    </message>
    <message>
        <location line="+25"/>
        <source>（无数据）</source>
        <translation>(no data)</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>时间：%1</source>
        <translation>Time: %1</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>方向：%1</source>
        <translation>Direction: %1</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>ID：%1（%2）</source>
        <translation>ID: %1 (%2)</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>帧类型：%1</source>
        <translation>Frame type: %1</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>DLC：%1 字节</source>
        <translation>DLC: %1 bytes</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>通道：CH%1</source>
        <translation>Channel: CH%1</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>数据：%1</source>
        <translation>Data: %1</translation>
    </message>
    <message>
        <location line="+28"/>
        <source>标准数据帧</source>
        <translation>Standard data frame</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>扩展数据帧</source>
        <translation>Extended data frame</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>远程帧</source>
        <translation>Remote frame</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>错误帧</source>
        <translation>Error frame</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>状态帧</source>
        <translation>Status frame</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>无匹配的 DBC 报文定义</source>
        <translation>No matching DBC message definition</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>DBC 结构解码成功</source>
        <translation>DBC structure decoded successfully</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>DBC 部分解析或存在警告</source>
        <translation>DBC partially decoded or has warnings</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>DBC 结构解码失败</source>
        <translation>DBC structure decode failed</translation>
    </message>
</context>
<context>
    <name>MainWindow</name>
    <message>
        <location filename="mainwindow.ui" line="+14"/>
        <location filename="mainwindow.cpp" line="+266"/>
        <source>QCanAnalyzer</source>
        <translation>QCanAnalyzer</translation>
    </message>
    <message>
        <location filename="mainwindow.cpp" line="+280"/>
        <source>QCanAnalyzer %1 - CAN Bus Debug Tool</source>
        <translation>QCanAnalyzer %1 - CAN Bus Debug Tool</translation>
    </message>
    <message>
        <location line="-397"/>
        <source>文件(&amp;F)</source>
        <translation>&amp;File</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>新建会话(&amp;N)</source>
        <translation>&amp;New Session</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>会话管理器…</source>
        <translation>Session Manager…</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>打开工作区…</source>
        <translation>Open Workspace…</translation>
    </message>
    <message>
        <location line="+7"/>
        <location line="+516"/>
        <source>保存工作区</source>
        <translation>Save Workspace</translation>
    </message>
    <message>
        <location line="-510"/>
        <source>工作区另存为…</source>
        <translation>Save Workspace As…</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>关闭所有会话</source>
        <translation>Close All Sessions</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>退出(&amp;X)</source>
        <translation>E&amp;xit</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>窗口(&amp;W)</source>
        <translation>&amp;Window</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>水平平铺</source>
        <translation>Tile Horizontally</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>垂直平铺</source>
        <translation>Tile Vertically</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>取消拆分</source>
        <translation>Unsplit All</translation>
    </message>
    <message>
        <location line="+13"/>
        <source>帮助(&amp;H)</source>
        <translation>&amp;Help</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>关于(&amp;A)</source>
        <translation>&amp;About</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>关于 QCanAnalyzer</source>
        <translation>About QCanAnalyzer</translation>
    </message>
    <message>
        <source>&lt;h3&gt;QCanAnalyzer v%1&lt;/h3&gt;&lt;p&gt;CAN 总线调试分析工具&lt;/p&gt;&lt;p&gt;PCAN &amp;middot; gs_usb (candleLight) &amp;middot; ZCANFD &amp;middot; ZCAN &amp;middot; SocketCAN&lt;/p&gt;&lt;p&gt;CAN-FD 支持 &amp;middot; 多通道识别 &amp;middot; 帧间隔发送 &amp;middot; 多会话停靠&lt;/p&gt;&lt;p style=&apos;color:gray;&apos;&gt;AI 生成项目 — GitHub Copilot (DeepSeek V4.1 Flash)&lt;/p&gt;</source>
        <translation type="vanished">&lt;h3&gt;QCanAnalyzer v%1&lt;/h3&gt;&lt;p&gt;CAN Bus Debug &amp;amp; Analysis Tool&lt;/p&gt;&lt;p&gt;PCAN &amp;middot; gs_usb (candleLight) &amp;middot; ZCANFD &amp;middot; ZCAN &amp;middot; SocketCAN&lt;/p&gt;&lt;p&gt;CAN-FD Support &amp;middot; Multi-Channel &amp;middot; Frame Interval Send &amp;middot; Multi-Session Docking&lt;/p&gt;&lt;p style=&apos;color:gray;&apos;&gt;AI Generated — GitHub Copilot (DeepSeek V4.1 Flash)&lt;/p&gt;</translation>
    </message>
    <message>
        <location line="+40"/>
        <source>CAN 总线调试分析工具</source>
        <translation>CAN Bus Debug &amp; Analysis Tool</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>版本 %1</source>
        <translation>Version %1</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>支持设备</source>
        <translation>Supported adapters</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>PCAN · gs_usb (candleLight) · ZCANFD · ZCAN · SocketCAN</source>
        <translation>PCAN · gs_usb (candleLight) · ZCANFD · ZCAN · SocketCAN</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>主要功能</source>
        <translation>Key features</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>多会话管理 · CAN-FD · 实时 DBC 解析 · 历史回溯</source>
        <translation>Multi-session management · CAN-FD · Live DBC decoding · History review</translation>
    </message>
    <message>
        <source>PCANBasic.dll 为 PEAK-System 厂商组件；ControlCAN.dll 与 ControlCANFD.dll 为 ZLG 厂商组件。上述 DLL 的知识产权归各自厂商所有，不属于本项目。</source>
        <translation type="vanished">PCANBasic.dll is a PEAK-System component; ControlCAN.dll and ControlCANFD.dll are ZLG components. Intellectual property in these DLLs belongs to their respective vendors, not this project.</translation>
    </message>
    <message>
        <location line="+6"/>
        <location line="+4"/>
        <source>第三方库与著作权</source>
        <translation>Third-party libraries and copyright</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>本软件使用以下第三方库（按上游许可证整理）：</source>
        <translation>This software uses the following third-party libraries (per their upstream licenses):</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>• Qt 5.15 — © The Qt Company Ltd.；LGPL v3 / GPL v3 或商业许可</source>
        <translation>• Qt 5.15 — © The Qt Company Ltd.; LGPL v3 / GPL v3 or commercial license</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>• Qt Advanced Docking System 4.5.0 — © 2017 Uwe Kindler；LGPL v2.1+</source>
        <translation>• Qt Advanced Docking System 4.5.0 — © 2017 Uwe Kindler; LGPL v2.1+</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>• qhexedit2 — © 2010-2025 Winfried Simon；LGPL v2.1+</source>
        <translation>• qhexedit2 — © 2010-2025 Winfried Simon; LGPL v2.1+</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>• dbclib — © 2021 Ingemar Hedvall；MIT（Bison 生成代码：GPL v3 + 特殊例外；Flex 生成代码：BSD 风格许可）</source>
        <translation>• dbclib — © 2021 Ingemar Hedvall; MIT (Bison-generated code: GPL v3 + special exception; Flex-generated code: BSD-style license)</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>• candle API — © 2016 Hubert Denkmair；LGPL v3+</source>
        <translation>• candle API — © 2016 Hubert Denkmair; LGPL v3+</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>• CandleApiDriver（源自 cangaroo）— © 2016 Hubert Denkmair；GPL v2+</source>
        <translation>• CandleApiDriver (from cangaroo) — © 2016 Hubert Denkmair; GPL v2+</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>随附 DLL 的著作权：</source>
        <translation>Copyright of bundled DLLs:</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>• PCANBasic.dll — © 2026 PEAK-System Technik GmbH。保留所有权利。</source>
        <translation>• PCANBasic.dll — © 2026 PEAK-System Technik GmbH. All rights reserved.</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>• ControlCAN.dll / ControlCANFD.dll — © 珠海创芯科技有限公司。保留所有权利。</source>
        <translation>• ControlCAN.dll / ControlCANFD.dll — © 珠海创芯科技有限公司. All rights reserved.</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>上述 DLL 的知识产权归各自厂商所有，不属于本项目 MIT 许可证授权范围；使用及再分发须遵循相应厂商条款。</source>
        <translation>Intellectual property in these DLLs belongs to their respective vendors and is not covered by this project's MIT license; their use and redistribution are subject to the applicable vendor terms.</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>GitHub 项目：&lt;a href=&quot;%1&quot;&gt;github.com/greyskysoul/QCanAnalyzer&lt;/a&gt;</source>
        <translation>GitHub project: &lt;a href=&quot;%1&quot;&gt;github.com/greyskysoul/QCanAnalyzer&lt;/a&gt;</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>欢迎提交 Issue 与 PR，一起改进 QCanAnalyzer。</source>
        <translation>Issues and pull requests are welcome. Help make QCanAnalyzer better.</translation>
    </message>
    <message>
        <location line="+15"/>
        <source>语言(&amp;L)</source>
        <translation>&amp;Language</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>中文</source>
        <translation>中文</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>English</source>
        <translation>English</translation>
    </message>
    <message>
        <location line="+28"/>
        <location line="+141"/>
        <source>就绪  —  按 Ctrl+N 新建 CAN 会话</source>
        <translation>Ready  —  Press Ctrl+N to create a CAN session</translation>
    </message>
    <message>
        <location line="-89"/>
        <source>创建会话失败</source>
        <translation>Failed to create session</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>无法打开 CAN 设备</source>
        <translation>Unable to open CAN device</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>DBC 加载失败</source>
        <translation>Failed to Load DBC</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>已创建 raw 会话，但无法启用所选 DBC：
%1

%2

可在 DBC 页重新选择文件或重试。</source>
        <oldsource>已创建 raw 会话，但无法启用所选 DBC：
%1

可在 DBC 页重新选择文件或重试。</oldsource>
        <translation>The raw session was created, but the selected DBC could not be activated:
%1

%2

Choose another file or retry from the DBC tab.</translation>
    </message>
    <message>
        <location line="+2"/>
        <location line="+131"/>
        <location line="+23"/>
        <location line="+60"/>
        <location line="+23"/>
        <source>未知错误</source>
        <translation>Unknown error</translation>
    </message>
    <message>
        <location line="-227"/>
        <source>已创建会话 — 当前共 %1 个会话</source>
        <translation>Session created — %1 session(s) active</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>所有会话已关闭</source>
        <translation>All sessions closed</translation>
    </message>
    <message>
        <location line="+69"/>
        <source> - 工作区：%1</source>
        <translation> - Workspace: %1</translation>
    </message>
    <message>
        <location line="+21"/>
        <source>会话历史读取失败</source>
        <translation>Failed to Read Session History</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>无法读取会话历史文件：
%1

%2

本次运行不会修改该文件。</source>
        <translation>Unable to read the session history file:
%1

%2

The file will not be modified during this run.</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>会话历史版本不兼容</source>
        <translation>Incompatible Session History Version</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>会话历史文件由更新版本创建或无法转换：
%1

%2

找到以下兼容备份，请选择要使用的备份（取消则不使用备份）：</source>
        <translation>The session history file was created by a newer version or cannot be converted:
%1

%2

The following compatible backups were found. Choose one to use (Cancel to not use a backup):</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>已从兼容备份恢复会话历史</source>
        <translation>Session history restored from a compatible backup</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>恢复会话历史失败</source>
        <translation>Failed to Restore Session History</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>会话历史文件不兼容</source>
        <translation>Session History File Incompatible</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>无法加载会话历史文件：
%1

%2

是否先备份原文件，再新建空的会话历史？
选择“否”将保留原文件，并在本次运行中禁用会话历史写入。</source>
        <translation>Unable to load the session history file:
%1

%2

Back up the original file and create a new empty session history?
Choosing No keeps the original file and disables session history writes for this run.</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>已备份原会话历史并新建：%1</source>
        <translation>Original session history backed up and recreated: %1</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>会话历史备份失败</source>
        <translation>Session History Backup Failed</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>会话历史写入已禁用（原文件未修改）</source>
        <translation>Session history writes are disabled (original file not modified)</translation>
    </message>
    <message>
        <location line="+16"/>
        <location line="+11"/>
        <source>会话历史保存失败：%1</source>
        <translation>Failed to save session history: %1</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>打开工作区</source>
        <translation>Open Workspace</translation>
    </message>
    <message>
        <location line="+1"/>
        <location line="+34"/>
        <source>QCanAnalyzer 工作区 (*.json);;所有文件 (*)</source>
        <translation>QCanAnalyzer Workspace (*.json);;All Files (*)</translation>
    </message>
    <message>
        <location line="-25"/>
        <location line="+17"/>
        <location line="+24"/>
        <source>没有活动会话，无法保存工作区</source>
        <translation>No active sessions. Saving a workspace is unavailable.</translation>
    </message>
    <message>
        <location line="-32"/>
        <location line="+23"/>
        <source>保存工作区失败</source>
        <translation>Failed to Save Workspace</translation>
    </message>
    <message>
        <location line="+14"/>
        <source>持久化模块未初始化</source>
        <translation>Persistence module is not initialized</translation>
    </message>
    <message>
        <location line="+18"/>
        <source>工作区已保存：%1</source>
        <translation>Workspace saved: %1</translation>
    </message>
    <message>
        <location line="+13"/>
        <location line="+18"/>
        <source>无法打开工作区</source>
        <translation>Unable to Open Workspace</translation>
    </message>
    <message>
        <location line="-17"/>
        <source>文件不存在或无法读取</source>
        <translation>The file does not exist or cannot be read</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>工作区版本不兼容</source>
        <translation>Incompatible Workspace Version</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>无法加载工作区文件：
%1

%2

找到以下兼容备份，请选择要使用的备份（取消则不使用备份）：</source>
        <translation>Unable to load the workspace file:
%1

%2

The following compatible backups were found. Choose one to use (Cancel to not use a backup):</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>无法加载工作区文件：
%1

%2

原文件未被修改。</source>
        <translation>Unable to load the workspace file:
%1

%2

The original file was not modified.</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>载入工作区</source>
        <translation>Load Workspace</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>载入工作区会关闭当前全部 %1 个会话，并替换为工作区中的 %2 个会话。当前会话中尚未保存的数据可能丢失。确定继续吗？</source>
        <translation>Loading this workspace will close all %1 current sessions and replace them with %2 workspace sessions. Unsaved data in current sessions may be lost. Continue?</translation>
    </message>
    <message>
        <source>打开工作区将关闭当前 %1 个会话，并恢复工作区中的 %2 个会话。是否继续？</source>
        <translation type="vanished">Opening the workspace will close the current %1 sessions and restore %2 sessions from the workspace. Continue?</translation>
    </message>
    <message>
        <location line="+31"/>
        <source>工作区恢复提示</source>
        <translation>Workspace Restore Notes</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>已打开工作区：%1（恢复 %2 个会话，跳过 %3 个）</source>
        <translation>Workspace opened: %1 (%2 sessions restored, %3 skipped)</translation>
    </message>
    <message>
        <location line="+48"/>
        <source>打开会话提示</source>
        <translation>Open Session Notes</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>已打开历史会话</source>
        <translation>Historical session opened</translation>
    </message>
</context>
<context>
    <name>MockCanAdapter</name>
    <message>
        <location filename="can/mockcanadapter.h" line="+25"/>
        <source>MockCAN (虚拟)</source>
        <translation>MockCAN (Virtual)</translation>
    </message>
    <message>
        <location filename="can/mockcanadapter.cpp" line="+23"/>
        <source>MockCAN #%1</source>
        <translation>MockCAN #%1</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>虚拟 CAN 通道 %1 (仅 Debug)</source>
        <translation>Virtual CAN Channel %1 (Debug Only)</translation>
    </message>
</context>
<context>
    <name>Persistence</name>
    <message>
        <location filename="persistence/persistenceutil.cpp" line="+98"/>
        <source>文件不存在：%1</source>
        <translation>File does not exist: %1</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>无法读取文件：%1（%2）</source>
        <translation>Unable to read file: %1 (%2)</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>JSON 解析失败：%1（偏移 %2）</source>
        <translation>JSON parse failed: %1 (offset %2)</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>JSON 根节点不是对象</source>
        <translation>JSON root is not an object</translation>
    </message>
    <message>
        <location line="+14"/>
        <source>无法创建目录：%1</source>
        <translation>Unable to create directory: %1</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>无法写入文件：%1（%2）</source>
        <translation>Unable to write file: %1 (%2)</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>写入文件失败：%1（%2）</source>
        <translation>Failed to write file: %1 (%2)</translation>
    </message>
    <message>
        <location line="+12"/>
        <source>文件格式不匹配：期望 %1，实际 %2</source>
        <translation>File format mismatch: expected %1, got %2</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>(缺失)</source>
        <translation>(missing)</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>缺少有效的 schemaVersion</source>
        <translation>Missing valid schemaVersion</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>文件由更新版本创建（schemaVersion %1，当前支持 %2）</source>
        <translation>File was created by a newer version (schemaVersion %1, currently supported %2)</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>缺少 createdByVersion</source>
        <translation>Missing createdByVersion</translation>
    </message>
    <message>
        <location line="+54"/>
        <source>内部错误：视图配置输出为空</source>
        <translation>Internal error: view config output is null</translation>
    </message>
    <message>
        <location line="+13"/>
        <source>缺少 endpoint 对象</source>
        <translation>Missing endpoint object</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>endpoint 的 adapterType/channel 无效</source>
        <translation>Invalid endpoint adapterType/channel</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>缺少 connection 对象</source>
        <translation>Missing connection object</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>无法识别的仲裁域波特率：%1</source>
        <translation>Unrecognized arbitration baud rate: %1</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>无法识别的数据域波特率：%1</source>
        <translation>Unrecognized data baud rate: %1</translation>
    </message>
    <message>
        <location line="+53"/>
        <source>要备份的文件不存在：%1</source>
        <translation>File to back up does not exist: %1</translation>
    </message>
    <message>
        <location line="+14"/>
        <source>无法生成备份文件：%1</source>
        <translation>Unable to create backup file: %1</translation>
    </message>
</context>
<context>
    <name>PersistenceController</name>
    <message>
        <location filename="ui/persistencecontroller.cpp" line="+171"/>
        <source>无法恢复会话“%1”：%2</source>
        <translation>Unable to restore session &quot;%1&quot;: %2</translation>
    </message>
    <message>
        <location line="+2"/>
        <location line="+13"/>
        <source>未知错误</source>
        <translation>Unknown error</translation>
    </message>
    <message>
        <location line="-2"/>
        <source>会话“%1”的 DBC 加载失败：%2</source>
        <translation>DBC failed to load for session &quot;%1&quot;: %2</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>工作区布局恢复失败，已使用默认布局</source>
        <translation>Unable to restore workspace layout; using the default layout</translation>
    </message>
    <message>
        <location line="+27"/>
        <source>(未命名会话)</source>
        <translation>(Unnamed session)</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>DBC 文件不存在</source>
        <translation>DBC File Not Found</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>无法找到会话“%1”使用的 DBC 文件：
%2

是否重新定位该文件？</source>
        <translation>Unable to find the DBC file used by session &quot;%1&quot;:
%2

Relocate the file?</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>重新定位…</source>
        <translation>Relocate…</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>跳过该 DBC</source>
        <translation>Skip This DBC</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>重新定位 DBC 文件</source>
        <translation>Relocate DBC File</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>DBC 文件 (*.dbc);;所有文件 (*)</source>
        <translation>DBC Files (*.dbc);;All Files (*)</translation>
    </message>
</context>
<context>
    <name>QObject</name>
    <message>
        <location filename="libs/Qt-Advanced-Docking-System/src/DockAreaTitleBar.cpp" line="+201"/>
        <source>List All Tabs</source>
        <translation>List All Tabs</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>Detach Group</source>
        <translation>Detach Group</translation>
    </message>
    <message>
        <location line="+27"/>
        <source>Minimize</source>
        <translation>Minimize</translation>
    </message>
    <message>
        <location filename="libs/Qt-Advanced-Docking-System/src/DockWidgetTab.cpp" line="+266"/>
        <source>Close Tab</source>
        <translation>Close Tab</translation>
    </message>
</context>
<context>
    <name>SessionConfigDialog</name>
    <message>
        <location filename="ui/sessionconfigdialog.ui" line="+20"/>
        <source>新建 CAN 会话</source>
        <translation>New CAN Session</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>&lt;b style=&apos;font-size:14px; color:#2c3e50;&apos;&gt;会话参数配置&lt;/b&gt;</source>
        <translation>&lt;b style=&apos;font-size:14px; color:#2c3e50;&apos;&gt;Session Configuration&lt;/b&gt;</translation>
    </message>
    <message>
        <location line="+24"/>
        <source>适配器:</source>
        <translation>Adapter:</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>CAN 设备:</source>
        <translation>CAN Device:</translation>
    </message>
    <message>
        <location line="+19"/>
        <source>刷新</source>
        <translation>Refresh</translation>
    </message>
    <message>
        <location line="+21"/>
        <location filename="ui/sessionconfigdialog.cpp" line="+252"/>
        <location line="+14"/>
        <source>波特率:</source>
        <translation>Baud Rate:</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>启用 CAN-FD (需设备支持)</source>
        <translation>Enable CAN-FD (device support required)</translation>
    </message>
    <message>
        <location line="+22"/>
        <source>数据域波特率:</source>
        <translation>Data Baud Rate:</translation>
    </message>
    <message>
        <location line="+13"/>
        <source>视图标题:</source>
        <translation>View title:</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>留空则使用默认标题</source>
        <translation>Leave empty for the default title</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>DBC 文件:</source>
        <translation>DBC file:</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>可选，留空则不加载 DBC</source>
        <translation>Optional; leave empty to skip DBC</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>浏览…</source>
        <translation>Browse…</translation>
    </message>
    <message>
        <location filename="ui/sessionconfigdialog.cpp" line="-230"/>
        <source>MockCAN (虚拟调试)</source>
        <translation>MockCAN (Virtual Debug)</translation>
    </message>
    <message>
        <location line="+23"/>
        <source>选择 DBC 文件</source>
        <translation>Select DBC File</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>DBC 文件 (*.dbc);;所有文件 (*)</source>
        <translation>DBC Files (*.dbc);;All Files (*)</translation>
    </message>
    <message>
        <location line="+13"/>
        <location line="+189"/>
        <source>创建会话</source>
        <translation>Create Session</translation>
    </message>
    <message>
        <location line="-188"/>
        <location line="+189"/>
        <source>取消</source>
        <translation>Cancel</translation>
    </message>
    <message>
        <location line="-181"/>
        <source>提示</source>
        <translation>Info</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>请选择有效的 CAN 设备</source>
        <translation>Please select a valid CAN device</translation>
    </message>
    <message>
        <location line="+18"/>
        <source>点击「刷新」扫描设备</source>
        <translation>Click Refresh to scan devices</translation>
    </message>
    <message>
        <location line="+1"/>
        <location line="+1"/>
        <location line="+57"/>
        <source>请点击刷新按钮扫描设备</source>
        <translation>Click Refresh to scan devices</translation>
    </message>
    <message>
        <location line="-11"/>
        <source>该设备已打开，将复用现有连接（连接参数不可修改）</source>
        <translation>This device is already open; the existing connection will be reused (connection parameters are read-only).</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>该设备已被以下视图打开，将复用现有连接：%1</source>
        <translation>This device is already open in the following views; the existing connection will be reused: %1</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>、</source>
        <translation>, </translation>
    </message>
    <message>
        <location line="+50"/>
        <source>使用中</source>
        <translation>In use</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>未检测到设备</source>
        <translation>No device detected</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>⚠ 请使用 ip link 命令配置 CAN 接口波特率
   例: sudo ip link set can0 type can bitrate 500000</source>
        <translation>⚠ Use ip link to configure CAN baud rate
   e.g.: sudo ip link set can0 type can bitrate 500000</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>⚠ 未检测到设备，请检查连接和驱动</source>
        <translation>⚠ No device detected, check connections and driver</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>如已连接ZCAN设备, 请断开所有ZCAN会话后重新扫描</source>
        <translation>If ZCAN is connected, close all ZCAN sessions before rescanning</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>✓ 检测到 %1 个设备</source>
        <translation>✓ %1 device(s) detected</translation>
    </message>
    <message>
        <location line="+3"/>
        <source>已连接的ZCAN设备不会被重新扫描
断开所有ZCAN会话后可获取最新设备列表</source>
        <translation>Connected ZCAN devices will not be re-scanned.
Close all ZCAN sessions to get the latest device list.</translation>
    </message>
    <message>
        <location line="+13"/>
        <location line="+16"/>
        <source>仲裁域波特率:</source>
        <translation>Arbitration Baud Rate:</translation>
    </message>
</context>
<context>
    <name>SessionManager</name>
    <message>
        <location filename="persistence/sessionmanager.cpp" line="+29"/>
        <source>不支持从 schemaVersion %1 迁移到 %2</source>
        <translation>Migration from schemaVersion %1 to %2 is not supported</translation>
    </message>
    <message>
        <location line="+90"/>
        <source>会话历史缺少 records 数组</source>
        <translation>Session history is missing the records array</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>会话历史第 %1 条记录不是对象</source>
        <translation>Session history record %1 is not an object</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>会话历史第 %1 条记录无效：%2</source>
        <translation>Session history record %1 is invalid: %2</translation>
    </message>
    <message>
        <location line="+101"/>
        <source>备份文件不存在：%1</source>
        <translation>Backup file does not exist: %1</translation>
    </message>
    <message>
        <location line="+55"/>
        <source>会话配置缺少 viewId</source>
        <translation>Session config is missing viewId</translation>
    </message>
</context>
<context>
    <name>SessionManagerDialog</name>
    <message>
        <location filename="ui/sessionmanagerdialog.cpp" line="+43"/>
        <source>会话管理器</source>
        <translation>Session Manager</translation>
    </message>
    <message>
        <location line="+9"/>
        <source>这里保存历史打开过的会话配置（不含 CAN 帧历史）。可新建会话、重新打开历史会话或删除记录。</source>
        <translation>Session configurations opened previously are stored here (not CAN frame history). You can create a new session, reopen a historical session, or delete a record.</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>会话历史写入当前已禁用：配置文件不可写或版本不兼容。</source>
        <translation>Session history writes are currently disabled: the config file is not writable or its version is incompatible.</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>标题</source>
        <translation>Title</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>设备</source>
        <translation>Device</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>连接参数</source>
        <translation>Connection</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>DBC</source>
        <translation>DBC</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>最近打开</source>
        <translation>Last Opened</translation>
    </message>
    <message>
        <location line="+15"/>
        <source>暂无历史会话记录。</source>
        <translation>No session history records yet.</translation>
    </message>
    <message>
        <location line="+6"/>
        <source>新建会话…</source>
        <translation>New Session…</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>打开</source>
        <translation>Open</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>删除</source>
        <translation>Delete</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>关闭</source>
        <translation>Close</translation>
    </message>
    <message>
        <location line="+120"/>
        <source>删除会话记录</source>
        <translation>Delete Session Record</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>确定要删除历史会话记录“%1”吗？
仅删除历史记录，不会关闭当前已打开的会话。</source>
        <translation>Delete the historical session record &quot;%1&quot;?
This only deletes the history record and does not close any open session.</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>删除会话记录失败</source>
        <translation>Failed to Delete Session Record</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>未知错误</source>
        <translation>Unknown error</translation>
    </message>
</context>
<context>
    <name>UndoStack</name>
    <message>
        <location filename="libs/qhexedit2/src/commands.cpp" line="+132"/>
        <source>Inserting %1 bytes</source>
        <translation>Inserting %1 bytes</translation>
    </message>
    <message>
        <location line="+22"/>
        <source>Delete %1 chars</source>
        <translation>Delete %1 chars</translation>
    </message>
    <message>
        <location line="+25"/>
        <source>Overwrite %1 chars</source>
        <translation>Overwrite %1 chars</translation>
    </message>
</context>
<context>
    <name>WelcomeWidget</name>
    <message>
        <location filename="ui/welcomewidget.ui" line="+20"/>
        <source>WelcomeWidget</source>
        <translation>WelcomeWidget</translation>
    </message>
    <message>
        <location line="+44"/>
        <source>QCanAnalyzer</source>
        <translation>QCanAnalyzer</translation>
    </message>
    <message>
        <location line="+10"/>
        <source>CAN 总线调试分析工具</source>
        <translation>CAN Bus Debug &amp; Analysis Tool</translation>
    </message>
    <message>
        <location line="+26"/>
        <source>多会话 · CAN-FD · 实时 DBC 解析与历史回溯</source>
        <translation>Multi-session · CAN-FD · Live DBC decoding and history review</translation>
    </message>
    <message>
        <location line="+28"/>
        <source>载入工作区</source>
        <translation>Load Workspace</translation>
    </message>
    <message>
        <location line="+22"/>
        <source>新建会话</source>
        <translation>New Session</translation>
    </message>
    <message>
        <location line="+22"/>
        <source>打开会话</source>
        <translation>Open Session</translation>
    </message>
    <message>
        <location line="+7"/>
        <source>快捷键：Ctrl+N 新建会话</source>
        <translation>Shortcut: Ctrl+N to create a session</translation>
    </message>
    <message>
        <source>欢迎提交 Issue 与 PR，一起改进 QCanAnalyzer</source>
        <translation type="vanished">Issues and pull requests are welcome. Help make QCanAnalyzer better.</translation>
    </message>
    <message>
        <source>&lt;a href=&quot;https://github.com/greyskysoul/QCanAnalyzer&quot;&gt;github.com/greyskysoul/QCanAnalyzer&lt;/a&gt;</source>
        <translation type="vanished">&lt;a href=&quot;https://github.com/greyskysoul/QCanAnalyzer&quot;&gt;github.com/greyskysoul/QCanAnalyzer&lt;/a&gt;</translation>
    </message>
    <message>
        <source>PCAN · gs_usb (candleLight) · SocketCAN  ｜  多通道识别  ｜  CAN-FD 数据  ｜  周期/帧数发送可打断</source>
        <translation type="vanished">PCAN · gs_usb (candleLight) · SocketCAN  |  Multi-Channel  |  CAN-FD Data  |  Periodic/Counted Send with Interrupt</translation>
    </message>
    <message>
        <source>＋ 新建 CAN 会话</source>
        <translation type="vanished">+ New CAN Session</translation>
    </message>
    <message>
        <source>提示: 按 Ctrl+N 快速新建会话</source>
        <translation type="vanished">Tip: Press Ctrl+N to quickly create a session</translation>
    </message>
</context>
<context>
    <name>WorkspaceFile</name>
    <message>
        <location filename="persistence/workspacefile.cpp" line="+31"/>
        <source>不支持从 schemaVersion %1 迁移到 %2</source>
        <translation>Migration from schemaVersion %1 to %2 is not supported</translation>
    </message>
    <message>
        <location line="+86"/>
        <source>工作区缺少 views 数组</source>
        <translation>Workspace is missing the views array</translation>
    </message>
    <message>
        <location line="+12"/>
        <source>工作区第 %1 个视图不是对象</source>
        <translation>Workspace view %1 is not an object</translation>
    </message>
    <message>
        <location line="+8"/>
        <source>工作区第 %1 个视图配置无效：%2</source>
        <translation>Workspace view %1 config is invalid: %2</translation>
    </message>
</context>
<context>
    <name>ads::CAutoHideTab</name>
    <message>
        <location filename="libs/Qt-Advanced-Docking-System/src/AutoHideTab.cpp" line="+394"/>
        <source>Detach</source>
        <translation>Detach</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>Pin To...</source>
        <translation>Pin To...</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Top</source>
        <translation>Top</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Left</source>
        <translation>Left</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Right</source>
        <translation>Right</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Bottom</source>
        <translation>Bottom</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Unpin (Dock)</source>
        <translation>Unpin (Dock)</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Close</source>
        <translation>Close</translation>
    </message>
</context>
<context>
    <name>ads::CDockAreaTitleBar</name>
    <message>
        <location filename="libs/Qt-Advanced-Docking-System/src/DockAreaTitleBar.cpp" line="+564"/>
        <source>Detach</source>
        <translation>Detach</translation>
    </message>
    <message>
        <location line="+0"/>
        <source>Detach Group</source>
        <translation>Detach Group</translation>
    </message>
    <message>
        <location line="+5"/>
        <location line="+56"/>
        <source>Unpin (Dock)</source>
        <translation>Unpin (Dock)</translation>
    </message>
    <message>
        <location line="-56"/>
        <location line="+61"/>
        <source>Pin Group</source>
        <translation>Pin Group</translation>
    </message>
    <message>
        <location line="-55"/>
        <source>Pin Group To...</source>
        <translation>Pin Group To...</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Top</source>
        <translation>Top</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Left</source>
        <translation>Left</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Right</source>
        <translation>Right</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Bottom</source>
        <translation>Bottom</translation>
    </message>
    <message>
        <location line="+8"/>
        <location line="+54"/>
        <source>Minimize</source>
        <translation>Minimize</translation>
    </message>
    <message>
        <location line="-53"/>
        <location line="+4"/>
        <location line="+49"/>
        <source>Close</source>
        <translation>Close</translation>
    </message>
    <message>
        <location line="-49"/>
        <location line="+58"/>
        <source>Close Group</source>
        <translation>Close Group</translation>
    </message>
    <message>
        <location line="-52"/>
        <source>Close Other Groups</source>
        <translation>Close Other Groups</translation>
    </message>
    <message>
        <location line="+35"/>
        <source>Pin Active Tab (Press Ctrl to Pin Group)</source>
        <translation>Pin Active Tab (Press Ctrl to Pin Group)</translation>
    </message>
    <message>
        <location line="+13"/>
        <source>Close Active Tab</source>
        <translation>Close Active Tab</translation>
    </message>
</context>
<context>
    <name>ads::CDockManager</name>
    <message>
        <location filename="libs/Qt-Advanced-Docking-System/src/DockManager.cpp" line="+519"/>
        <source>Show View</source>
        <translation>Show View</translation>
    </message>
</context>
<context>
    <name>ads::CDockWidgetTab</name>
    <message>
        <location filename="libs/Qt-Advanced-Docking-System/src/DockWidgetTab.cpp" line="+285"/>
        <source>Detach</source>
        <translation>Detach</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Pin</source>
        <translation>Pin</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Pin To...</source>
        <translation>Pin To...</translation>
    </message>
    <message>
        <location line="+2"/>
        <source>Top</source>
        <translation>Top</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Left</source>
        <translation>Left</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Right</source>
        <translation>Right</translation>
    </message>
    <message>
        <location line="+1"/>
        <source>Bottom</source>
        <translation>Bottom</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>Close</source>
        <translation>Close</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Close Others</source>
        <translation>Close Others</translation>
    </message>
</context>
</TS>
