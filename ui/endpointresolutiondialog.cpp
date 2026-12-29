#include "endpointresolutiondialog.h"
#include "materialstyle.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFont>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

EndpointResolutionDialog::EndpointResolutionDialog(
    const QVector<EndpointIssue> &issues,
    const QVector<QPair<CanEndpointKey, QString>> &available,
    QWidget *parent)
    : QDialog(parent)
    , m_issues(issues)
    , m_available(available)
{
    setObjectName(QStringLiteral("endpointResolutionDialog"));
    setWindowTitle(tr("端点替换"));
    setModal(true);
    setMinimumWidth(620);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);

    auto *intro = new QLabel(
        tr("以下保存的 endpoint 当前不可用。请为每个端点选择替换为当前可用的 endpoint，或跳过恢复对应会话："),
        this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    if (m_available.isEmpty()) {
        auto *noneLabel = new QLabel(tr("当前没有检测到可用的 endpoint，只能跳过恢复这些会话。"), this);
        noneLabel->setWordWrap(true);
        noneLabel->setStyleSheet(QStringLiteral("color:#b26a00;"));
        layout->addWidget(noneLabel);
    }

    for (const EndpointIssue &issue : m_issues) {
        auto *title = new QLabel(issue.displayName, this);
        QFont font = title->font();
        font.setBold(true);
        title->setFont(font);
        layout->addWidget(title);

        if (!issue.viewTitles.isEmpty()) {
            auto *titles = new QLabel(
                tr("受影响会话：%1").arg(issue.viewTitles.join(tr("、"))), this);
            titles->setWordWrap(true);
            layout->addWidget(titles);
        }

        auto *combo = new QComboBox(this);
        combo->setObjectName(QStringLiteral("endpointReplacementCombo"));
        combo->addItem(tr("跳过恢复这些会话"), -1);
        for (int i = 0; i < m_available.size(); ++i)
            combo->addItem(m_available.at(i).second, i);
        layout->addWidget(combo);
        m_combos.append(combo);
    }

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("应用"));
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    MaterialStyle::setButtonVariant(buttons->button(QDialogButtonBox::Ok),
                                    MaterialStyle::ButtonVariant::Filled);
    MaterialStyle::setButtonVariant(buttons->button(QDialogButtonBox::Cancel),
                                    MaterialStyle::ButtonVariant::Text);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

QVector<EndpointChoice> EndpointResolutionDialog::choices() const
{
    QVector<EndpointChoice> result;
    result.reserve(m_combos.size());
    for (QComboBox *combo : m_combos) {
        EndpointChoice choice;
        const int index = combo->currentData().toInt();
        if (index < 0 || index >= m_available.size()) {
            choice.skip = true;
        } else {
            choice.skip = false;
            choice.replacement = m_available.at(index).first;
        }
        result.append(choice);
    }
    return result;
}
