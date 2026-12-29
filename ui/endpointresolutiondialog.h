#ifndef ENDPOINTRESOLUTIONDIALOG_H
#define ENDPOINTRESOLUTIONDIALOG_H

#include "can/canendpoint.h"

#include <QDialog>
#include <QPair>
#include <QStringList>
#include <QVector>

class QComboBox;

/// 打开工作区/会话时无法找到保存的 endpoint 的替换选择项。
struct EndpointIssue {
    CanEndpointKey endpoint;
    QString displayName;
    QStringList viewTitles;
};

struct EndpointChoice {
    bool skip = true;
    CanEndpointKey replacement;
};

/// 逐项为不可用的 endpoint 选择替换目标或跳过恢复对应会话。
class EndpointResolutionDialog : public QDialog
{
    Q_OBJECT

public:
    EndpointResolutionDialog(const QVector<EndpointIssue> &issues,
                             const QVector<QPair<CanEndpointKey, QString>> &available,
                             QWidget *parent = nullptr);

    QVector<EndpointChoice> choices() const;

private:
    QVector<EndpointIssue> m_issues;
    QVector<QPair<CanEndpointKey, QString>> m_available;
    QVector<QComboBox *> m_combos;
};

#endif // ENDPOINTRESOLUTIONDIALOG_H
