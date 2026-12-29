#include "framesignaldialog.h"
#include "dbcstatusicons.h"
#include "materialstyle.h"

#include <QColor>
#include <QFont>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

FrameSignalDialog::FrameSignalDialog(const CanMessage &frame,
                                     const DbcDecodeResult &decode,
                                     const DbcMessageDefinition *definition,
                                     QWidget *parent)
    : QDialog(parent)
    , m_frame(frame)
    , m_decode(decode)
{
    setObjectName(QStringLiteral("frameSignalDialog"));
    setWindowTitle(m_decode.messageName.isEmpty()
                       ? tr("帧信号详情")
                       : tr("帧信号详情 - %1").arg(m_decode.messageName));
    setModal(false);
    setAttribute(Qt::WA_DeleteOnClose);
    resize(900, 520);

    if (definition) {
        m_definition = *definition;
        m_hasDefinition = true;
    }

    buildUi();
    populateSignals();
    populateRawInfo();
}

void FrameSignalDialog::buildUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(6);

    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setObjectName(QStringLiteral("frameSummaryLabel"));
    m_summaryLabel->setWordWrap(true);
    m_summaryLabel->setTextFormat(Qt::RichText);
    m_summaryLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    const QString statusIcon = QStringLiteral(
        "<img src=\"%1\" width=\"18\" height=\"18\"/>")
        .arg(dbcStatusIconResourcePath(m_decode.status));
    if (!m_decode.messageName.isEmpty()) {
        m_summaryLabel->setText(
            tr("报文 %1 · ID %2 · %3 · DBC 状态 %4 %5 · 解出信号 %6 个")
                .arg(m_decode.messageName.toHtmlEscaped(),
                     m_frame.idString().toHtmlEscaped(),
                     frameFormatText().toHtmlEscaped(), statusIcon,
                     statusTitle().toHtmlEscaped())
                .arg(m_decode.signalValues.size()));
    } else {
        m_summaryLabel->setText(
            tr("ID %1 · %2 · DBC 状态 %3 %4 · 未匹配到报文定义")
                .arg(m_frame.idString().toHtmlEscaped(),
                     frameFormatText().toHtmlEscaped(), statusIcon,
                     statusTitle().toHtmlEscaped()));
    }
    layout->addWidget(m_summaryLabel);

    m_warningLabel = new QLabel(this);
    m_warningLabel->setObjectName(QStringLiteral("frameWarningLabel"));
    m_warningLabel->setWordWrap(true);
    m_warningLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_warningLabel->setStyleSheet(QStringLiteral("color:#b26a00;"));
    if (!m_decode.warnings.isEmpty()) {
        QStringList lines;
        for (const QString &warning : m_decode.warnings)
            lines.append(QStringLiteral("• ") + warning);
        m_warningLabel->setText(lines.join(QLatin1Char('\n')));
    } else {
        m_warningLabel->setVisible(false);
    }
    layout->addWidget(m_warningLabel);

    m_signalTree = new QTreeWidget(this);
    m_signalTree->setObjectName(QStringLiteral("frameSignalTree"));
    m_signalTree->setColumnCount(7);
    m_signalTree->setHeaderLabels(
        {tr("信号"), tr("物理值"), tr("单位"), tr("枚举"),
         tr("原始值"), tr("位定义"), tr("说明")});
    m_signalTree->setRootIsDecorated(false);
    m_signalTree->setAlternatingRowColors(true);
    m_signalTree->setUniformRowHeights(true);
    m_signalTree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_signalTree->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_signalTree->setSortingEnabled(false);
    m_signalTree->header()->setStretchLastSection(false);
    for (int column = 0; column < 6; ++column)
        m_signalTree->header()->setSectionResizeMode(column, QHeaderView::ResizeToContents);
    m_signalTree->header()->setSectionResizeMode(6, QHeaderView::Stretch);
    connect(m_signalTree, &QTreeWidget::itemDoubleClicked,
            this, &FrameSignalDialog::onSignalDoubleClicked);
    layout->addWidget(m_signalTree, 1);

    m_emptyLabel = new QLabel(this);
    m_emptyLabel->setObjectName(QStringLiteral("frameSignalEmptyLabel"));
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setWordWrap(true);
    m_emptyLabel->setTextFormat(Qt::RichText);
    m_emptyLabel->setStyleSheet(QStringLiteral("color:#5f6368;"));
    QString emptyText =
        tr("该帧没有成功解出的信号。\nDBC 状态：%1 %2")
            .arg(statusIcon, statusTitle().toHtmlEscaped());
    emptyText.replace(QLatin1Char('\n'), QStringLiteral("<br/>"));
    m_emptyLabel->setText(emptyText);
    layout->addWidget(m_emptyLabel, 1);

    m_rawInfoToggle = new QToolButton(this);
    m_rawInfoToggle->setObjectName(QStringLiteral("frameRawInfoToggleBtn"));
    m_rawInfoToggle->setCheckable(true);
    m_rawInfoToggle->setChecked(false);
    m_rawInfoToggle->setAutoRaise(true);
    m_rawInfoToggle->setArrowType(Qt::RightArrow);
    m_rawInfoToggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_rawInfoToggle->setText(tr("CAN 帧原始信息"));
    MaterialStyle::setButtonVariant(m_rawInfoToggle, MaterialStyle::ButtonVariant::Text);
    connect(m_rawInfoToggle, &QToolButton::toggled,
            this, &FrameSignalDialog::onRawInfoToggled);
    layout->addWidget(m_rawInfoToggle);

    m_rawInfoEdit = new QPlainTextEdit(this);
    m_rawInfoEdit->setObjectName(QStringLiteral("frameRawInfoEdit"));
    m_rawInfoEdit->setReadOnly(true);
    m_rawInfoEdit->setMaximumHeight(130);
    m_rawInfoEdit->setFont(QFont(QStringLiteral("Consolas"), 9));
    m_rawInfoEdit->setVisible(false);
    layout->addWidget(m_rawInfoEdit);
}

void FrameSignalDialog::populateSignals()
{
    const bool hasSignals = !m_decode.signalValues.isEmpty();
    m_signalTree->setVisible(hasSignals);
    m_emptyLabel->setVisible(!hasSignals);
    if (!hasSignals)
        return;

    for (const DbcSignalValue &value : m_decode.signalValues) {
        const DbcSignalDefinition *definition = nullptr;
        if (m_hasDefinition) {
            for (const DbcSignalDefinition &candidate : m_definition.signalDefinitions) {
                if (candidate.name == value.name) {
                    definition = &candidate;
                    break;
                }
            }
        }

        auto *item = new QTreeWidgetItem(m_signalTree);
        item->setText(0, value.name);
        item->setText(1, value.valueText.isEmpty()
                              ? QString::number(value.value, 'g', 15)
                              : value.valueText);
        item->setText(2, value.unit);
        if (!value.enumText.isEmpty())
            item->setText(3, value.enumText);
        else if (value.unknownEnum)
            item->setText(3, tr("未定义枚举"));
        else
            item->setText(3, QStringLiteral("—"));
        item->setText(4, value.rawValueText);
        if (definition) {
            item->setText(5, tr("%1|%2 @%3")
                                 .arg(definition->bitStart)
                                 .arg(definition->bitLength)
                                 .arg(definition->littleEndian ? tr("Intel 小端")
                                                               : tr("Motorola 大端")));
            if (!definition->comment.isEmpty())
                item->setToolTip(0, definition->comment);
        } else {
            item->setText(5, QStringLiteral("—"));
        }
        item->setText(6, value.warning);
        if (value.outOfRange || value.unknownEnum) {
            item->setForeground(1, QColor(QStringLiteral("#b26a00")));
            item->setForeground(3, QColor(QStringLiteral("#b26a00")));
        }
        if (!value.warning.isEmpty())
            item->setForeground(6, QColor(QStringLiteral("#b26a00")));
    }
}

void FrameSignalDialog::populateRawInfo()
{
    const QString time = m_frame.timestamp.isValid()
        ? m_frame.timestamp.toString(QStringLiteral("yyyy-MM-dd hh:mm:ss.zzz"))
        : QStringLiteral("—");
    const QString direction = m_frame.direction == CanDirection::Rx
        ? QStringLiteral("Rx") : QStringLiteral("Tx");
    QString data = m_frame.dataHex();
    if (data.isEmpty())
        data = tr("（无数据）");

    QStringList lines;
    lines << tr("时间：%1").arg(time);
    lines << tr("方向：%1").arg(direction);
    lines << tr("ID：%1（%2）").arg(m_frame.idString(), frameFormatText());
    lines << tr("帧类型：%1").arg(m_frame.typeString());
    lines << tr("DLC：%1 字节").arg(m_frame.dlc);
    lines << tr("通道：CH%1").arg(m_frame.channel);
    lines << tr("数据：%1").arg(data);
    m_rawInfoEdit->setPlainText(lines.join(QLatin1Char('\n')));
}

void FrameSignalDialog::onSignalDoubleClicked(QTreeWidgetItem *item, int column)
{
    Q_UNUSED(column);
    if (!item || item->parent())
        return;
    const QString signalName = item->text(0);
    if (signalName.isEmpty())
        return;
    emit signalActivated(m_frame.id,
                         m_frame.type == CanFrameType::ExtendedData,
                         signalName);
    accept();
}

void FrameSignalDialog::onRawInfoToggled(bool checked)
{
    m_rawInfoEdit->setVisible(checked);
    m_rawInfoToggle->setArrowType(checked ? Qt::DownArrow : Qt::RightArrow);
}

QString FrameSignalDialog::frameFormatText() const
{
    QString text;
    switch (m_frame.type) {
    case CanFrameType::StandardData: text = tr("标准数据帧"); break;
    case CanFrameType::ExtendedData: text = tr("扩展数据帧"); break;
    case CanFrameType::Remote:       text = tr("远程帧"); break;
    case CanFrameType::Error:        text = tr("错误帧"); break;
    case CanFrameType::Status:       text = tr("状态帧"); break;
    }
    if (m_frame.isFd)
        text += QStringLiteral(" (CAN-FD)");
    return text;
}

QString FrameSignalDialog::statusTitle() const
{
    switch (m_decode.status) {
    case DbcDecodeStatus::NoMatch: return tr("无匹配的 DBC 报文定义");
    case DbcDecodeStatus::Ok:      return tr("DBC 结构解码成功");
    case DbcDecodeStatus::Partial: return tr("DBC 部分解析或存在警告");
    case DbcDecodeStatus::Invalid: return tr("DBC 结构解码失败");
    }
    return QString();
}
