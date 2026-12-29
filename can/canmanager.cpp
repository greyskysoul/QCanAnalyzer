#include "canmanager.h"
#ifndef Q_OS_LINUX
#include "can/pcanadapter.h"
#include "can/gsusbadapter.h"
#include "can/zcanfdadapter.h"
#include "can/zcanadapter.h"
#else
#include "can/zcanfdadapter.h"
#endif
#include "can/socketcanadapter.h"
#ifdef QT_DEBUG
#include "can/mockcanadapter.h"
#endif
#include <DockManager.h>
#include <DockWidget.h>
#include <DockAreaWidget.h>
#include <QDebug>
#include <QUuid>

namespace {

CanInterface *createAdapter(int adapterType)
{
    switch (static_cast<CanAdapterType>(adapterType)) {
#ifndef Q_OS_LINUX
    case CanAdapterType::PCAN:   return new PcanAdapter;
    case CanAdapterType::GsUsb:  return new GsUsbAdapter;
#endif
    case CanAdapterType::ZCANFD: return new ZcanFdAdapter;
#ifndef Q_OS_LINUX
    case CanAdapterType::ZCAN:   return new ZcanAdapter;
#endif
#ifdef Q_OS_LINUX
    case CanAdapterType::SocketCAN: return new SocketCanAdapter;
#endif
#ifdef QT_DEBUG
    case CanAdapterType::MockCan: return new MockCanAdapter;
#endif
    default:
#ifdef Q_OS_LINUX
        return new SocketCanAdapter;
#else
        return new PcanAdapter;
#endif
    }
}

} // namespace

CanManager::CanManager(ads::CDockManager *dockManager, QObject *parent)
    : QObject(parent)
    , m_dockManager(dockManager)
    , m_connectionManager(new CanConnectionManager(this))
{
}

QList<int> CanManager::supportedAdapterTypes()
{
    QList<int> types;
#ifndef Q_OS_LINUX
    types << static_cast<int>(CanAdapterType::PCAN)
          << static_cast<int>(CanAdapterType::GsUsb);
#else
    types << static_cast<int>(CanAdapterType::SocketCAN);
#endif
    types << static_cast<int>(CanAdapterType::ZCANFD);
#ifndef Q_OS_LINUX
    types << static_cast<int>(CanAdapterType::ZCAN);
#endif
#ifdef QT_DEBUG
    types << static_cast<int>(CanAdapterType::MockCan);
#endif
    return types;
}

QList<CanDeviceInfo> CanManager::scanDevices(int adapterType)
{
    switch (static_cast<CanAdapterType>(adapterType)) {
#ifndef Q_OS_LINUX
    case CanAdapterType::PCAN: {
        PcanAdapter adapter;
        return adapter.scanDevices();
    }
    case CanAdapterType::GsUsb: {
        GsUsbAdapter adapter;
        return adapter.scanDevices();
    }
#endif
    case CanAdapterType::ZCANFD: {
        ZcanFdAdapter adapter;
        return adapter.scanDevices();
    }
#ifndef Q_OS_LINUX
    case CanAdapterType::ZCAN: {
        ZcanAdapter adapter;
        return adapter.scanDevices();
    }
#endif
#ifdef Q_OS_LINUX
    case CanAdapterType::SocketCAN: {
        SocketCanAdapter adapter;
        return adapter.scanDevices();
    }
#endif
#ifdef QT_DEBUG
    case CanAdapterType::MockCan: {
        MockCanAdapter adapter;
        return adapter.scanDevices();
    }
#endif
    default:
        return {};
    }
}

QString CanManager::adapterTypeName(int adapterType)
{
    switch (static_cast<CanAdapterType>(adapterType)) {
#ifndef Q_OS_LINUX
    case CanAdapterType::PCAN:  return QStringLiteral("PCAN");
    case CanAdapterType::GsUsb: return QStringLiteral("gs_usb");
#endif
    case CanAdapterType::ZCANFD: return QStringLiteral("ZCANFD");
#ifndef Q_OS_LINUX
    case CanAdapterType::ZCAN:  return QStringLiteral("ZCAN");
#endif
#ifdef Q_OS_LINUX
    case CanAdapterType::SocketCAN: return QStringLiteral("SocketCAN");
#endif
#ifdef QT_DEBUG
    case CanAdapterType::MockCan: return QStringLiteral("MockCAN");
#endif
    default: return tr("未知适配器 (%1)").arg(adapterType);
    }
}

QString CanManager::endpointDisplayName(const CanEndpointKey &endpoint)
{
    const QString adapter = adapterTypeName(endpoint.adapterType);
    const QString device = endpoint.deviceId.isEmpty()
        ? defaultDeviceName(endpoint.adapterType, endpoint.channel)
        : endpoint.deviceId;
    return tr("%1 · %2（通道 %3）").arg(adapter, device).arg(endpoint.channel);
}

CanManager::~CanManager()
{
    QList<int> ids = m_sessions.keys();
    for (int id : ids)
        closeSession(id);
}

QString CanManager::defaultDeviceName(int adapterType, int channel)
{
    switch (static_cast<CanAdapterType>(adapterType)) {
#ifndef Q_OS_LINUX
    case CanAdapterType::PCAN:  return PcanAdapter::channelName(channel);
    case CanAdapterType::GsUsb: return GsUsbAdapter::channelName(channel);
#endif
    case CanAdapterType::ZCANFD: return ZcanFdAdapter::channelName(channel);
#ifndef Q_OS_LINUX
    case CanAdapterType::ZCAN:  return ZcanAdapter::channelName(channel);
#endif
#ifdef Q_OS_LINUX
    case CanAdapterType::SocketCAN: return QStringLiteral("can0");
#endif
    default: return QString("CAN-%1").arg(channel);
    }
}

CanEndpointKey CanManager::endpointKey(int adapterType, int channel, const QString &deviceName)
{
    CanEndpointKey key;
    key.adapterType = adapterType;
    key.channel = channel;
    key.deviceId = deviceName.trimmed();
    return key;
}

CanConnection *CanManager::connection(const CanEndpointKey &endpoint) const
{
    return m_connectionManager->connection(endpoint);
}

QStringList CanManager::viewTitlesForEndpoint(const CanEndpointKey &endpoint) const
{
    QStringList titles;
    for (CanSessionWidget *widget : m_sessions) {
        if (widget->endpoint() == endpoint)
            titles.append(widget->viewTitle());
    }
    return titles;
}

QString CanManager::defaultViewTitle(const CanEndpointKey &endpoint, const QString &baseName) const
{
    QSet<QString> used;
    for (CanSessionWidget *widget : m_sessions) {
        if (widget->endpoint() == endpoint)
            used.insert(widget->viewTitle());
    }
    if (!used.contains(baseName))
        return baseName;

    for (int n = 2; ; ++n) {
        const QString candidate = tr("%1 视图 %2").arg(baseName).arg(n);
        if (!used.contains(candidate))
            return candidate;
    }
}

CanSessionWidget *CanManager::createSession(int channel, CanBaudRate baud,
                                            bool isCanFd, int adapterType,
                                            const QString &deviceName,
                                            CanDataBaudRate dataBaud,
                                            const QString &viewTitle,
                                            QString *error,
                                            const QString &viewId)
{
    if (error) error->clear();

    const QString devName = deviceName.trimmed().isEmpty()
        ? defaultDeviceName(adapterType, channel)
        : deviceName.trimmed();
    const CanEndpointKey endpoint = endpointKey(adapterType, channel, devName);
    const CanConnectionParams params{baud, isCanFd ? dataBaud : CanDataBaudRate::None};

    CanConnection *existing = m_connectionManager->connection(endpoint);
    if (existing && existing->params() != params) {
        if (error) *error = tr("该设备已由其他视图使用不同的连接参数，请先关闭该设备的全部视图后再重新创建");
        return nullptr;
    }

    int id = m_nextSessionId++;
    auto *widget = new CanSessionWidget(id);
    if (!viewId.trimmed().isEmpty())
        widget->setViewId(viewId);
    for (CanSessionWidget *existingWidget : m_sessions) {
        if (existingWidget->viewId() == widget->viewId()) {
            widget->setViewId(QUuid::createUuid().toString(QUuid::WithoutBraces));
            break;
        }
    }
    QString title = viewTitle.trimmed();
    if (title.isEmpty())
        title = defaultViewTitle(endpoint, devName);

    CanConnection *connection = m_connectionManager->acquire(
        endpoint, params, [adapterType]() { return createAdapter(adapterType); },
        widget, error);
    if (!connection) {
        delete widget;
        return nullptr;
    }

    widget->bindConnection(connection, title);
    m_sessions[id] = widget;

    auto *dockWidget = new ads::CDockWidget(m_dockManager, title);
    dockWidget->setObjectName(
        QStringLiteral("sessionDock-%1").arg(widget->viewId()));
    dockWidget->setWidget(widget);
    dockWidget->setFeature(ads::CDockWidget::DockWidgetClosable, true);
    dockWidget->setFeature(ads::CDockWidget::DockWidgetMovable, true);
    dockWidget->setFeature(ads::CDockWidget::DockWidgetFloatable, true);

    m_dockWidgets[id] = dockWidget;

    // 所有会话共用同一个标签组
    if (m_sessions.size() == 1)
        m_lastArea = m_dockManager->addDockWidget(ads::CenterDockWidgetArea, dockWidget);
    else
        addToExistingTabGroup(dockWidget);

    connect(dockWidget, &ads::CDockWidget::closed, this, [this, id]() {
        if (!m_closingSessions.contains(id))
            closeSession(id);
    });

    // 兜底：closeSession 未触发时（如父窗口直接析构）仍清理 dock
    connect(widget, &QObject::destroyed, this, [this, id]() {
        m_closingSessions.remove(id);
        const bool hadSession = m_sessions.remove(id) > 0;
        if (m_dockWidgets.contains(id)) {
            m_dockWidgets.take(id)->deleteLater();
        }
        if (hadSession && m_sessions.isEmpty()) {
            m_lastArea = nullptr;
            emit allSessionsClosed();
        }
    });

    emit sessionCreated(id);
    return widget;
}

void CanManager::addToExistingTabGroup(ads::CDockWidget *dockWidget)
{
    if (!findValidArea()) {
        m_lastArea = m_dockManager->addDockWidget(
            ads::CenterDockWidgetArea, dockWidget);
        return;
    }

    m_dockManager->addDockWidgetTabToArea(dockWidget, m_lastArea);
}

bool CanManager::findValidArea()
{
    if (!m_lastArea || !m_dockManager) return false;

    QList<ads::CDockAreaWidget*> areas = m_dockManager->openedDockAreas();
    if (!areas.contains(m_lastArea))
        m_lastArea = areas.isEmpty() ? nullptr : areas.first();
    return m_lastArea != nullptr;
}

void CanManager::closeSession(int sessionId)
{
    if (m_closingSessions.contains(sessionId)) return;
    m_closingSessions.insert(sessionId);

    if (m_sessions.contains(sessionId)) {
        CanSessionWidget *w = m_sessions.value(sessionId);
        emit sessionClosing(sessionId, w->viewConfig());
        m_sessions.remove(sessionId);
        // 先解除该视图的订阅；最后一个订阅者离开时共享连接才关闭适配器。
        if (CanConnection *conn = w->connection())
            m_connectionManager->release(conn, w);
        w->deleteLater();
    }

    if (m_dockWidgets.contains(sessionId)) {
        ads::CDockWidget *dw = m_dockWidgets.take(sessionId);
        dw->deleteLater();
    }

    emit sessionClosed(sessionId);

    if (m_sessions.isEmpty()) {
        m_lastArea = nullptr;
        emit allSessionsClosed();
    }
}

QList<CanSessionWidget*> CanManager::sessions() const
{
    return m_sessions.values();
}

CanSessionWidget *CanManager::session(int sessionId) const
{
    return m_sessions.value(sessionId, nullptr);
}

CanSessionWidget *CanManager::sessionByViewId(const QString &viewId) const
{
    for (CanSessionWidget *widget : m_sessions) {
        if (widget->viewId() == viewId)
            return widget;
    }
    return nullptr;
}

void CanManager::activateSession(int sessionId)
{
    ads::CDockWidget *dockWidget = m_dockWidgets.value(sessionId, nullptr);
    if (!dockWidget)
        return;
    dockWidget->toggleView(true);
    dockWidget->raise();
    if (QWidget *content = dockWidget->widget())
        content->setFocus();
}

int CanManager::sessionCount() const
{
    return m_sessions.size();
}

bool CanManager::hasSessions() const
{
    return !m_sessions.isEmpty();
}
