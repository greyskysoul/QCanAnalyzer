#ifndef CANCONNECTION_H
#define CANCONNECTION_H

#include "can/canendpoint.h"
#include "can/caninterface.h"
#include "can/canmessage.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QTimer>

/// 一个物理 endpoint 的共享连接。
///
/// 连接拥有唯一的 CanInterface 实例并负责其 open/close；视图只订阅连接
/// 发出的帧、错误和状态信号。连接本身不持有视图级过滤器或解码状态。
class CanConnection : public QObject
{
    Q_OBJECT

public:
    explicit CanConnection(const CanEndpointKey &endpoint,
                           const CanConnectionParams &params,
                           CanInterface *adapter,
                           QObject *parent = nullptr);
    ~CanConnection() override;

    const CanEndpointKey &endpoint() const { return m_endpoint; }
    const CanConnectionParams &params() const { return m_params; }
    CanInterface *adapter() const { return m_adapter; }

    bool isOpen() const;
    bool isAlive() const;
    bool isLost() const { return m_lost; }
    const QString &lastError() const { return m_lastError; }

    /// 幂等地打开适配器；已经打开时不会再次调用 adapter->open()。
    bool open(QString *error = nullptr);
    void close();

    /// 发送一帧；成功时只在此处生成一次 TX 事件（不伪造 RX 事件）。
    bool sendMessage(const CanMessage &msg, QString *error = nullptr);

    bool attachSubscriber(QObject *subscriber);
    bool detachSubscriber(QObject *subscriber);
    int subscriberCount() const { return m_subscribers.size(); }
    QList<QObject *> subscribers() const { return m_subscribers; }

public slots:
    /// 由 500ms 健康定时器调用；也允许测试直接触发。
    void checkAlive();

signals:
    void frameReceived(const CanMessage &msg);
    void frameTransmitted(const CanMessage &msg);
    void errorOccurred(const QString &error);
    void opened();
    void closed();
    void connectionLost(const QString &error);
    void subscribersChanged(int count);
    void lastSubscriberDetached();

private slots:
    void onAdapterMessageReceived(const CanMessage &msg);
    void onAdapterError(const QString &error);
    void onHealthTimeout();

private:
    void setError(const QString &error);

    CanEndpointKey m_endpoint;
    CanConnectionParams m_params;
    CanInterface *m_adapter = nullptr;
    QTimer *m_healthTimer = nullptr;
    QList<QObject *> m_subscribers;
    QString m_lastError;
    bool m_lost = false;
};

#endif // CANCONNECTION_H
