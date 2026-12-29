#ifndef SESSIONVIEWCONFIG_H
#define SESSIONVIEWCONFIG_H

#include "can/canendpoint.h"

#include <QList>
#include <QMap>
#include <QString>

/// 视图级过滤设置（属于单个会话视图，可随工作区/会话历史持久化）。
struct SessionFilterConfig {
    bool passAll = true;               // true = 不过滤，所有报文通过
    QString idText;                    // ID / ID-Mask 过滤文本
    QMap<int, bool> channelEnabled;    // 通道使能，缺省视为 true
};

/// 可持久化的会话视图配置。
///
/// 不包含 raw 历史消息、实时信号值或 DBC 解析缓存。dbcPath 在内存中始终为
/// 解析后的绝对路径；工作区保存时再转换为相对/绝对路径，会话历史始终保存绝对路径。
struct SessionViewConfig {
    QString viewId;                    // 视图稳定标识，用于映射 dock 布局与历史记录
    CanEndpointKey endpoint;
    CanConnectionParams params;
    QString viewTitle;
    QString dbcPath;
    bool autoScroll = true;
    SessionFilterConfig filter;
    QList<int> dbcSplitterSizes;       // DBC 页信号监视/历史分栏尺寸（可选）
};

#endif // SESSIONVIEWCONFIG_H
