#include "can/canconnectionmanager.h"

CanConnectionManager::CanConnectionManager(QObject *parent)
    : QObject(parent)
{
}

CanConnectionManager::~CanConnectionManager()
{
    const QList<CanConnection *> connections = m_connections.values();
    m_connections.clear();
    for (CanConnection *connection : connections) {
        connection->close();
        delete connection;
    }
}

CanConnection *CanConnectionManager::acquire(const CanEndpointKey &endpoint,
                                             const CanConnectionParams &params,
                                             const AdapterFactory &adapterFactory,
                                             QObject *subscriber,
                                             QString *error)
{
    if (error) error->clear();

    if (!subscriber) {
        if (error) *error = tr("订阅者为空");
        return nullptr;
    }
    if (!endpoint.isValid()) {
        if (error) *error = tr("无效的 CAN endpoint");
        return nullptr;
    }

    CanConnection *existing = m_connections.value(endpoint, nullptr);
    if (existing) {
        if (existing->params() != params) {
            if (error) *error = tr("该 CAN endpoint 已以不同参数打开，不能静默改写共享连接配置");
            return nullptr;
        }
        // 断线后连接仍由现有视图持有；新订阅者到来时尝试以原参数恢复共享连接。
        if (!existing->isOpen()) {
            QString openError;
            if (!existing->open(&openError)) {
                if (error) *error = openError.isEmpty() ? tr("打开 CAN 设备失败") : openError;
                return nullptr;
            }
        }
        existing->attachSubscriber(subscriber);
        return existing;
    }

    if (!adapterFactory) {
        if (error) *error = tr("未提供 CAN 适配器工厂");
        return nullptr;
    }

    CanInterface *adapter = adapterFactory();
    if (!adapter) {
        if (error) *error = tr("无法创建 CAN 适配器");
        return nullptr;
    }

    auto *connection = new CanConnection(endpoint, params, adapter, this);
    connect(connection, &CanConnection::lastSubscriberDetached,
            this, [this, connection]() { removeConnection(connection); });

    QString openError;
    if (!connection->open(&openError)) {
        if (error) *error = openError.isEmpty() ? tr("打开 CAN 设备失败") : openError;
        delete connection;
        return nullptr;
    }

    m_connections.insert(endpoint, connection);
    connection->attachSubscriber(subscriber);
    emit connectionCreated(connection);
    return connection;
}

bool CanConnectionManager::release(CanConnection *connection, QObject *subscriber)
{
    if (!connection)
        return false;
    return connection->detachSubscriber(subscriber);
}

void CanConnectionManager::releaseAll(QObject *subscriber)
{
    const QList<CanConnection *> current = m_connections.values();
    for (CanConnection *connection : current) {
        if (connection->subscribers().contains(subscriber))
            connection->detachSubscriber(subscriber);
    }
}

CanConnection *CanConnectionManager::connection(const CanEndpointKey &endpoint) const
{
    return m_connections.value(endpoint, nullptr);
}

void CanConnectionManager::removeConnection(CanConnection *connection)
{
    if (!connection)
        return;

    // 只移除 map 中对应的值，避免同 endpoint 被重新创建时误删新连接。
    for (auto it = m_connections.begin(); it != m_connections.end(); ) {
        if (it.value() == connection)
            it = m_connections.erase(it);
        else
            ++it;
    }

    connection->close();
    emit connectionClosed(connection);
    connection->deleteLater();
}
