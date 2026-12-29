#include "persistencecontroller.h"
#include "can/canmanager.h"
#include "ui/endpointresolutiondialog.h"

#include <DockManager.h>

#include <QAbstractButton>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHash>
#include <QMessageBox>
#include <QPair>
#include <QSet>

#include <algorithm>

PersistenceController::PersistenceController(CanManager *canManager,
                                             ads::CDockManager *dockManager,
                                             QWidget *parentWindow, QObject *parent)
    : QObject(parent)
    , m_canManager(canManager)
    , m_dockManager(dockManager)
    , m_parentWindow(parentWindow)
{
}

bool PersistenceController::preflightEndpoints(QVector<SessionViewConfig> *configs)
{
    if (!configs || configs->isEmpty())
        return true;

    QSet<int> referencedTypes;
    for (const SessionViewConfig &config : *configs)
        referencedTypes.insert(config.endpoint.adapterType);

    QVector<CanEndpointKey> available;
    auto addAvailable = [&available](const CanEndpointKey &key) {
        if (key.isValid() && !available.contains(key))
            available.append(key);
    };
    auto addScannedDevices = [this, &addAvailable](int adapterType) {
        const QList<CanDeviceInfo> devices = CanManager::scanDevices(adapterType);
        for (const CanDeviceInfo &device : devices) {
            CanEndpointKey key;
            key.adapterType = adapterType;
            key.channel = device.channel;
            key.deviceId = device.name;
            addAvailable(key);
        }
    };

    for (int adapterType : referencedTypes)
        addScannedDevices(adapterType);

    auto hasUnavailable = [this, &available, configs]() {
        for (const SessionViewConfig &config : *configs) {
            if (!available.contains(config.endpoint))
                return true;
        }
        return false;
    };

    // 只有存在不可用 endpoint 时才扫描其他适配器，供用户选择替换目标。
    if (hasUnavailable()) {
        const QList<int> supportedTypes = CanManager::supportedAdapterTypes();
        for (int adapterType : supportedTypes) {
            if (!referencedTypes.contains(adapterType))
                addScannedDevices(adapterType);
        }
    }

    // ZCAN/ZCANFD 扫描会剔除当前被本应用使用的设备；补回运行中的连接。
    if (m_canManager) {
        const QList<CanConnection *> connections = m_canManager->connections();
        for (CanConnection *connection : connections) {
            if (connection)
                addAvailable(connection->endpoint());
        }
    }

    QVector<CanEndpointKey> unavailable;
    for (const SessionViewConfig &config : *configs) {
        if (!available.contains(config.endpoint)
            && !unavailable.contains(config.endpoint)) {
            unavailable.append(config.endpoint);
        }
    }
    if (unavailable.isEmpty())
        return true;

    QVector<EndpointIssue> issues;
    for (const CanEndpointKey &key : unavailable) {
        EndpointIssue issue;
        issue.endpoint = key;
        issue.displayName = CanManager::endpointDisplayName(key);
        for (const SessionViewConfig &config : *configs) {
            if (config.endpoint == key) {
                const QString title = config.viewTitle.trimmed().isEmpty()
                    ? CanManager::endpointDisplayName(config.endpoint)
                    : config.viewTitle;
                issue.viewTitles.append(title);
            }
        }
        issues.append(issue);
    }

    QVector<QPair<CanEndpointKey, QString>> availableChoices;
    for (const CanEndpointKey &key : available) {
        availableChoices.append(qMakePair(key, CanManager::endpointDisplayName(key)));
    }
    std::sort(availableChoices.begin(), availableChoices.end(),
              [](const QPair<CanEndpointKey, QString> &a,
                 const QPair<CanEndpointKey, QString> &b) {
                  return QString::localeAwareCompare(a.second, b.second) < 0;
              });

    EndpointResolutionDialog dialog(issues, availableChoices, m_parentWindow);
    if (dialog.exec() != QDialog::Accepted)
        return false;

    const QVector<EndpointChoice> choices = dialog.choices();
    QHash<CanEndpointKey, int> issueIndex;
    for (int i = 0; i < issues.size(); ++i)
        issueIndex.insert(issues.at(i).endpoint, i);

    QVector<SessionViewConfig> kept;
    for (const SessionViewConfig &config : *configs) {
        SessionViewConfig resolved = config;
        const int index = issueIndex.value(config.endpoint, -1);
        if (index >= 0 && index < choices.size()) {
            const EndpointChoice &choice = choices.at(index);
            if (choice.skip)
                continue;
            resolved.endpoint = choice.replacement;
        }
        kept.append(resolved);
    }
    *configs = kept;
    return true;
}

PersistenceController::RestoreReport PersistenceController::restoreViews(
    const QVector<SessionViewConfig> &configs, const QByteArray &dockState)
{
    RestoreReport report;
    QHash<QString, QString> dbcResolution;
    for (const SessionViewConfig &source : configs) {
        SessionViewConfig config = source;
        if (!config.dbcPath.isEmpty()) {
            const QString key = QDir::cleanPath(config.dbcPath);
            if (!QFileInfo::exists(key)) {
                if (!dbcResolution.contains(key)) {
                    dbcResolution.insert(key, promptRelocateDbc(key, config.viewTitle));
                }
                config.dbcPath = dbcResolution.value(key);
            }
        }

        const bool isCanFd = config.params.dataBaud != CanDataBaudRate::None;
        QString error;
        CanSessionWidget *widget = m_canManager->createSession(
            config.endpoint.channel, config.params.baud, isCanFd,
            config.endpoint.adapterType, config.endpoint.deviceId,
            config.params.dataBaud, config.viewTitle, &error, config.viewId);
        if (!widget) {
            ++report.skipped;
            const QString title = config.viewTitle.trimmed().isEmpty()
                ? CanManager::endpointDisplayName(config.endpoint)
                : config.viewTitle;
            report.errors.append(tr("无法恢复会话“%1”：%2")
                                     .arg(title,
                                          error.isEmpty() ? tr("未知错误") : error));
            continue;
        }

        widget->applyViewConfig(config);
        if (!config.dbcPath.isEmpty()) {
            QString dbcError;
            if (!widget->loadDbcFile(config.dbcPath, &dbcError)) {
                const QString title = config.viewTitle.trimmed().isEmpty()
                    ? CanManager::endpointDisplayName(config.endpoint)
                    : config.viewTitle;
                report.errors.append(tr("会话“%1”的 DBC 加载失败：%2")
                                         .arg(title,
                                              dbcError.isEmpty() ? tr("未知错误")
                                                                 : dbcError));
            }
        }
        ++report.restored;
    }

    if (!dockState.isEmpty() && report.restored > 0 && m_dockManager) {
        if (!m_dockManager->restoreState(dockState, 1))
            report.errors.append(tr("工作区布局恢复失败，已使用默认布局"));
    }
    return report;
}

QVector<SessionViewConfig> PersistenceController::currentViewConfigs() const
{
    QVector<SessionViewConfig> configs;
    if (!m_canManager)
        return configs;
    const QList<CanSessionWidget *> sessions = m_canManager->sessions();
    for (CanSessionWidget *widget : sessions)
        configs.append(widget->viewConfig());
    return configs;
}

QByteArray PersistenceController::saveDockState() const
{
    if (!m_dockManager)
        return QByteArray();
    return m_dockManager->saveState(1);
}

QString PersistenceController::promptRelocateDbc(const QString &missingPath,
                                                 const QString &viewTitle) const
{
    const QString title = viewTitle.trimmed().isEmpty()
        ? tr("(未命名会话)") : viewTitle;
    QMessageBox box(QMessageBox::Question, tr("DBC 文件不存在"),
                    tr("无法找到会话“%1”使用的 DBC 文件：\n%2\n\n是否重新定位该文件？")
                        .arg(title, QDir::toNativeSeparators(missingPath)),
                    QMessageBox::Yes | QMessageBox::No, m_parentWindow);
    box.button(QMessageBox::Yes)->setText(tr("重新定位…"));
    box.button(QMessageBox::No)->setText(tr("跳过该 DBC"));
    if (box.exec() != QMessageBox::Yes)
        return QString();

    const QString startDirectory = QFileInfo(missingPath).absolutePath();
    const QString chosen = QFileDialog::getOpenFileName(
        m_parentWindow, tr("重新定位 DBC 文件"), startDirectory,
        tr("DBC 文件 (*.dbc);;所有文件 (*)"));
    if (chosen.trimmed().isEmpty())
        return QString();
    return QFileInfo(chosen).absoluteFilePath();
}
