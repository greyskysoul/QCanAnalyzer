#ifndef CANCONNECTIONMANAGER_H
#define CANCONNECTIONMANAGER_H

#include "can/canconnection.h"

#include <QHash>
#include <QList>
#include <QObject>

#include <functional>

/// 管理物理 endpoint 到 CanConnection 的映射。
///
/// 同一 endpoint 只创建一个连接和适配器；新订阅者复用已有连接，且必须
/// 使用一致的物理参数。最后一个订阅者解除后关闭并移除连接。
class CanConnectionManager : public QObject
{
    Q_OBJECT

public:
    using AdapterFactory = std::function<CanInterface *()>;

    explicit CanConnectionManager(QObject *parent = nullptr);
    ~CanConnectionManager() override;

    /// 获取（或创建）连接并登记订阅者。
    /// 失败（参数冲突、adapter 创建/打开失败）时返回 nullptr 并填写 error。
    CanConnection *acquire(const CanEndpointKey &endpoint,
                           const CanConnectionParams &params,
                           const AdapterFactory &adapterFactory,
                           QObject *subscriber,
                           QString *error = nullptr);

    bool release(CanConnection *connection, QObject *subscriber);
    void releaseAll(QObject *subscriber);

    CanConnection *connection(const CanEndpointKey &endpoint) const;
    int connectionCount() const { return m_connections.size(); }
    QList<CanConnection *> connections() const { return m_connections.values(); }

signals:
    void connectionCreated(CanConnection *connection);
    void connectionClosed(CanConnection *connection);

private:
    void removeConnection(CanConnection *connection);

    QHash<CanEndpointKey, CanConnection *> m_connections;
};

#endif // CANCONNECTIONMANAGER_H
