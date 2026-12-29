#ifndef CANENDPOINT_H
#define CANENDPOINT_H

#include "can/caninterface.h"

#include <QHash>
#include <QString>

/// 物理 CAN endpoint 的唯一标识。
///
/// adapterType 取 CanAdapterType 的整数值；channel 是传给适配器 open() 的
/// 通道值（ZCAN/gs_usb 为复合编码，PCAN 为 16 位 handle，SocketCAN 为接口
/// 下标）；deviceId 是稳定的设备身份（如 SocketCAN 接口名、USB 设备路径），
/// 没有可用身份时可为空，但同类型同 channel 的不同设备应尽量填写。
struct CanEndpointKey {
    int adapterType = 0;
    int channel = -1;
    QString deviceId;

    bool isValid() const { return adapterType >= 0 && channel >= 0; }

    bool operator==(const CanEndpointKey &other) const
    {
        return adapterType == other.adapterType
            && channel == other.channel
            && deviceId == other.deviceId;
    }

    bool operator!=(const CanEndpointKey &other) const { return !(*this == other); }
};

inline uint qHash(const CanEndpointKey &key, uint seed = 0) noexcept
{
    return qHash(key.adapterType, seed)
         ^ qHash(key.channel, seed + 0x9e3779b9U)
         ^ qHash(key.deviceId, seed + 0x85ebca6bU);
}

/// 连接级物理参数。多个视图共享同一连接时必须完全一致；不在此处静默改值。
struct CanConnectionParams {
    CanBaudRate baud = CanBaudRate::BR_500K;
    CanDataBaudRate dataBaud = CanDataBaudRate::None;

    bool operator==(const CanConnectionParams &other) const
    {
        return baud == other.baud && dataBaud == other.dataBaud;
    }

    bool operator!=(const CanConnectionParams &other) const { return !(*this == other); }
};

#endif // CANENDPOINT_H
