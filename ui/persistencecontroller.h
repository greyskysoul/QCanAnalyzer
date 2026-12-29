#ifndef PERSISTENCECONTROLLER_H
#define PERSISTENCECONTROLLER_H

#include "can/sessionviewconfig.h"

#include <QByteArray>
#include <QObject>
#include <QStringList>
#include <QVector>

class QWidget;
class CanManager;
namespace ads { class CDockManager; }

/// 工作区/会话历史恢复时的交互逻辑：endpoint 预检与替换、DBC 重定位、视图创建。
class PersistenceController : public QObject
{
    Q_OBJECT

public:
    struct RestoreReport {
        int restored = 0;
        int skipped = 0;
        QStringList errors;
    };

    PersistenceController(CanManager *canManager,
                          ads::CDockManager *dockManager,
                          QWidget *parentWindow,
                          QObject *parent = nullptr);

    /// 扫描配置引用的 endpoint；对不可用项提示替换或跳过，会从 configs 移除被跳过的视图。
    /// 返回 false 表示用户取消，调用方应中止恢复且不改变当前会话。
    bool preflightEndpoints(QVector<SessionViewConfig> *configs);

    /// 按配置创建视图、应用视图设置、提示 DBC 重定位并恢复 dock 布局。
    RestoreReport restoreViews(const QVector<SessionViewConfig> &configs,
                               const QByteArray &dockState = QByteArray());

    QVector<SessionViewConfig> currentViewConfigs() const;
    QByteArray saveDockState() const;

private:
    QString promptRelocateDbc(const QString &missingPath, const QString &viewTitle) const;

    CanManager *m_canManager = nullptr;
    ads::CDockManager *m_dockManager = nullptr;
    QWidget *m_parentWindow = nullptr;
};

#endif // PERSISTENCECONTROLLER_H
