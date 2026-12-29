#include "can/canconnection.h"

#include <QDateTime>

namespace {
constexpr int kHealthIntervalMs = 500;
}

CanConnection::CanConnection(const CanEndpointKey &endpoint,
                             const CanConnectionParams &params,
                             CanInterface *adapter,
                             QObject *parent)
    : QObject(parent)
    , m_endpoint(endpoint)
    , m_params(params)
    , m_adapter(adapter)
    , m_healthTimer(new QTimer(this))
{
    if (m_adapter) {
        // 连接拥有适配器；调用方不再单独 delete。保留 QObject 父子关系以便析构清理。
        m_adapter->setParent(this);
        connect(m_adapter, &CanInterface::messageReceived,
                this, &CanConnection::onAdapterMessageReceived);
        connect(m_adapter, &CanInterface::errorOccurred,
                this, &CanConnection::onAdapterError);
    }

    m_healthTimer->setInterval(kHealthIntervalMs);
    connect(m_healthTimer, &QTimer::timeout,
            this, &CanConnection::onHealthTimeout);
}

CanConnection::~CanConnection()
{
    // 析构期间不向订阅者发信号，静默停止计时器并关闭适配器。
    if (m_healthTimer)
        m_healthTimer->stop();
    if (m_adapter && m_adapter->isOpen())
        m_adapter->close();
}

bool CanConnection::isOpen() const
{
    return m_adapter != nullptr && m_adapter->isOpen();
}

bool CanConnection::isAlive() const
{
    return isOpen() && m_adapter->isAlive();
}

void CanConnection::setError(const QString &error)
{
    m_lastError = error;
}

bool CanConnection::open(QString *error)
{
    if (!m_adapter) {
        setError(tr("未配置 CAN 适配器"));
        if (error) *error = m_lastError;
        return false;
    }

    if (m_adapter->isOpen()) {
        // 多视图共享时重复请求打开是幂等的，绝不重复调用 adapter->open()。
        m_lost = false;
        if (error) error->clear();
        return true;
    }

    m_lastError.clear();
    const bool ok = m_adapter->open(m_endpoint.channel, m_params.baud, m_params.dataBaud);
    if (!ok) {
        if (m_lastError.isEmpty())
            setError(tr("打开 CAN 设备失败 (通道 %1)").arg(m_endpoint.channel));
        if (error) *error = m_lastError;
        return false;
    }

    m_lost = false;
    if (!m_healthTimer->isActive())
        m_healthTimer->start();
    emit opened();
    if (error) error->clear();
    return true;
}

void CanConnection::close()
{
    if (m_healthTimer)
        m_healthTimer->stop();

    if (m_adapter && m_adapter->isOpen()) {
        m_adapter->close();
        emit closed();
    }
}

bool CanConnection::sendMessage(const CanMessage &msg, QString *error)
{
    if (!m_adapter || !m_adapter->isOpen()) {
        setError(tr("CAN 连接未打开"));
        if (error) *error = m_lastError;
        emit errorOccurred(m_lastError);
        return false;
    }

    if (!m_adapter->sendMessage(msg)) {
        setError(tr("发送 CAN 帧失败"));
        if (error) *error = m_lastError;
        emit errorOccurred(m_lastError);
        return false;
    }

    // 成功发送只在这里生成一个共享 TX 事件；不根据 ID/payload/时间来猜测
    // 丢弃适配器上报的帧（当前适配器没有可可靠识别的 TX echo）。
    CanMessage tx = msg;
    tx.direction = CanDirection::Tx;
    if (!tx.timestamp.isValid())
        tx.timestamp = QDateTime::currentDateTime();
    m_lastError.clear();
    emit frameTransmitted(tx);
    if (error) error->clear();
    return true;
}

bool CanConnection::attachSubscriber(QObject *subscriber)
{
    if (!subscriber)
        return false;
    if (m_subscribers.contains(subscriber))
        return true;

    m_subscribers.append(subscriber);
    connect(subscriber, &QObject::destroyed, this, [this](QObject *obj) {
        detachSubscriber(obj);
    });
    emit subscribersChanged(m_subscribers.size());
    return true;
}

bool CanConnection::detachSubscriber(QObject *subscriber)
{
    if (!m_subscribers.removeOne(subscriber))
        return false;

    emit subscribersChanged(m_subscribers.size());
    if (m_subscribers.isEmpty())
        emit lastSubscriberDetached();
    return true;
}

void CanConnection::checkAlive()
{
    if (!m_adapter || !m_adapter->isOpen() || m_lost)
        return;
    if (m_adapter->isAlive())
        return;

    m_lost = true;
    setError(tr("CAN 设备已断开"));
    if (m_healthTimer)
        m_healthTimer->stop();
    if (m_adapter->isOpen())
        m_adapter->close();
    emit connectionLost(m_lastError);
    emit closed();
}

void CanConnection::onHealthTimeout()
{
    checkAlive();
}

void CanConnection::onAdapterMessageReceived(const CanMessage &msg)
{
    emit frameReceived(msg);
}

void CanConnection::onAdapterError(const QString &error)
{
    setError(error);
    emit errorOccurred(error);
}
