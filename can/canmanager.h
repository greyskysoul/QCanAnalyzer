#ifndef CANMANAGER_H
#define CANMANAGER_H

#include "can/canconnectionmanager.h"
#include "can/sessionviewconfig.h"
#include "ui/cansessionwidget.h"
#include <QObject>
#include <QMap>
#include <QSet>
#include <QStringList>

namespace ads {
    class CDockManager;
    class CDockWidget;
    class CDockAreaWidget;
}

/// CAN 会话管理器 —— 只负责会话与 dock 标签组的生命周期，不持有适配器
class CanManager : public QObject
{
    Q_OBJECT

public:
    explicit CanManager(ads::CDockManager *dockManager, QObject *parent = nullptr);
    ~CanManager() override;

    CanSessionWidget *createSession(int channel, CanBaudRate baud,
                                    bool isCanFd = false, int adapterType = 0,
                                    const QString &deviceName = {},
                                     CanDataBaudRate dataBaud = CanDataBaudRate::None,
                                     const QString &viewTitle = {},
                                     QString *error = nullptr,
                                     const QString &viewId = QString());
    void closeSession(int sessionId);

    QList<CanSessionWidget*> sessions() const;
    CanSessionWidget *session(int sessionId) const;
    CanSessionWidget *sessionByViewId(const QString &viewId) const;
    void activateSession(int sessionId);
    int sessionCount() const;
    bool hasSessions() const;

    /// 基于当前运行中视图的 endpoint 查找共享连接（不打开新连接）。
    CanConnection *connection(const CanEndpointKey &endpoint) const;
    QList<CanConnection *> connections() const { return m_connectionManager->connections(); }
    QStringList viewTitlesForEndpoint(const CanEndpointKey &endpoint) const;
    static CanEndpointKey endpointKey(int adapterType, int channel, const QString &deviceName);
    static QString defaultDeviceName(int adapterType, int channel);
    static QString adapterTypeName(int adapterType);
    static QString endpointDisplayName(const CanEndpointKey &endpoint);
    static QList<int> supportedAdapterTypes();
    static QList<CanDeviceInfo> scanDevices(int adapterType);

signals:
    void sessionCreated(int sessionId);
    /// 在视图对象移除前发出，携带最终视图配置供会话历史更新。
    void sessionClosing(int sessionId, const SessionViewConfig &config);
    void sessionClosed(int sessionId);
    void allSessionsClosed();

private:
    void addToExistingTabGroup(ads::CDockWidget *dockWidget);
    bool findValidArea();
    QString defaultViewTitle(const CanEndpointKey &endpoint, const QString &baseName) const;

    ads::CDockManager   *m_dockManager;
    CanConnectionManager *m_connectionManager = nullptr;
    ads::CDockAreaWidget *m_lastArea = nullptr; // 上一个会话所在的标签区域
    QMap<int, CanSessionWidget*> m_sessions;
    QMap<int, ads::CDockWidget*> m_dockWidgets;
    QSet<int> m_closingSessions; // 防重入
    int m_nextSessionId = 1;
};

#endif // CANMANAGER_H
