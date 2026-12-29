#include "sessionmanagerdialog.h"
#include "persistence/sessionmanager.h"
#include "can/canmanager.h"
#include "materialstyle.h"

#include <QAbstractItemView>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <algorithm>

namespace {

QString recordTitle(const SessionViewConfig &config)
{
    const QString title = config.viewTitle.trimmed();
    return title.isEmpty() ? CanManager::endpointDisplayName(config.endpoint) : title;
}

QString connectionText(const CanConnectionParams &params)
{
    const QString baud = baudRateString(params.baud);
    if (params.dataBaud == CanDataBaudRate::None)
        return baud;
    return QStringLiteral("%1 / FD %2")
        .arg(baud, dataBaudRateString(params.dataBaud));
}

} // namespace

SessionManagerDialog::SessionManagerDialog(SessionManager *manager, QWidget *parent)
    : QDialog(parent)
    , m_manager(manager)
{
    setObjectName(QStringLiteral("sessionManagerDialog"));
    setWindowTitle(tr("会话管理器"));
    setModal(true);
    resize(820, 440);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    auto *intro = new QLabel(
        tr("这里保存历史打开过的会话配置（不含 CAN 帧历史）。可新建会话、重新打开历史会话或删除记录。"),
        this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    m_noticeLabel = new QLabel(
        tr("会话历史写入当前已禁用：配置文件不可写或版本不兼容。"), this);
    m_noticeLabel->setWordWrap(true);
    m_noticeLabel->setStyleSheet(QStringLiteral("color:#b26a00;"));
    m_noticeLabel->setVisible(manager && !manager->isPersistenceEnabled());
    layout->addWidget(m_noticeLabel);

    m_table = new QTableWidget(this);
    m_table->setObjectName(QStringLiteral("sessionHistoryTable"));
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels(
        {tr("标题"), tr("设备"), tr("连接参数"), tr("DBC"), tr("最近打开")});
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setSortingEnabled(false);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    layout->addWidget(m_table, 1);

    m_emptyLabel = new QLabel(tr("暂无历史会话记录。"), this);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(QStringLiteral("color:#5f6368;"));
    layout->addWidget(m_emptyLabel);

    auto *buttons = new QHBoxLayout();
    m_newButton = new QPushButton(tr("新建会话…"), this);
    m_openButton = new QPushButton(tr("打开"), this);
    m_deleteButton = new QPushButton(tr("删除"), this);
    m_closeButton = new QPushButton(tr("关闭"), this);
    m_newButton->setObjectName(QStringLiteral("sessionManagerNewBtn"));
    m_openButton->setObjectName(QStringLiteral("sessionManagerOpenBtn"));
    m_deleteButton->setObjectName(QStringLiteral("sessionManagerDeleteBtn"));
    m_closeButton->setObjectName(QStringLiteral("sessionManagerCloseBtn"));
    MaterialStyle::setButtonVariant(m_newButton, MaterialStyle::ButtonVariant::Filled);
    MaterialStyle::setButtonVariant(m_openButton, MaterialStyle::ButtonVariant::Outlined);
    MaterialStyle::setButtonVariant(m_deleteButton, MaterialStyle::ButtonVariant::DangerText);
    MaterialStyle::setButtonVariant(m_closeButton, MaterialStyle::ButtonVariant::Text);
    buttons->addWidget(m_newButton);
    buttons->addWidget(m_openButton);
    buttons->addWidget(m_deleteButton);
    buttons->addStretch();
    buttons->addWidget(m_closeButton);
    layout->addLayout(buttons);

    connect(m_newButton, &QPushButton::clicked, this, &SessionManagerDialog::onNewClicked);
    connect(m_openButton, &QPushButton::clicked, this, &SessionManagerDialog::onOpenClicked);
    connect(m_deleteButton, &QPushButton::clicked, this, &SessionManagerDialog::onDeleteClicked);
    connect(m_closeButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_table, &QTableWidget::itemSelectionChanged,
            this, &SessionManagerDialog::onSelectionChanged);
    connect(m_table, &QTableWidget::cellDoubleClicked,
            this, [this](int, int) { onOpenClicked(); });

    refresh();
}

void SessionManagerDialog::refresh()
{
    m_table->setRowCount(0);
    m_selectedRecordId.clear();
    if (!m_manager) {
        updateButtons();
        return;
    }

    QVector<SessionRecord> records = m_manager->records();
    std::sort(records.begin(), records.end(),
              [](const SessionRecord &a, const SessionRecord &b) {
                  if (a.lastOpened.isValid() != b.lastOpened.isValid())
                      return a.lastOpened.isValid();
                  if (a.lastOpened != b.lastOpened)
                      return a.lastOpened > b.lastOpened;
                  return a.id < b.id;
              });

    m_table->setRowCount(records.size());
    for (int row = 0; row < records.size(); ++row) {
        const SessionRecord &record = records.at(row);
        const SessionViewConfig &config = record.config;
        auto *titleItem = new QTableWidgetItem(recordTitle(config));
        titleItem->setData(Qt::UserRole, record.id);
        m_table->setItem(row, 0, titleItem);

        auto *deviceItem = new QTableWidgetItem(
            CanManager::endpointDisplayName(config.endpoint));
        m_table->setItem(row, 1, deviceItem);

        m_table->setItem(row, 2, new QTableWidgetItem(connectionText(config.params)));

        const QString dbcName = config.dbcPath.isEmpty()
            ? QStringLiteral("—") : QFileInfo(config.dbcPath).fileName();
        auto *dbcItem = new QTableWidgetItem(dbcName);
        if (!config.dbcPath.isEmpty())
            dbcItem->setToolTip(config.dbcPath);
        m_table->setItem(row, 3, dbcItem);

        const QString timeText = record.lastOpened.isValid()
            ? record.lastOpened.toString(QStringLiteral("yyyy-MM-dd hh:mm"))
            : QStringLiteral("—");
        m_table->setItem(row, 4, new QTableWidgetItem(timeText));
    }

    m_emptyLabel->setVisible(records.isEmpty());
    m_table->clearSelection();
    updateButtons();
}

void SessionManagerDialog::updateButtons()
{
    const bool hasSelection = m_table->currentRow() >= 0
        && m_table->currentRow() < m_table->rowCount();
    m_openButton->setEnabled(hasSelection);
    m_deleteButton->setEnabled(hasSelection);
}

void SessionManagerDialog::onSelectionChanged()
{
    const QList<QTableWidgetItem *> selected = m_table->selectedItems();
    if (selected.isEmpty()) {
        m_selectedRecordId.clear();
    } else {
        QTableWidgetItem *first = m_table->item(selected.first()->row(), 0);
        m_selectedRecordId = first ? first->data(Qt::UserRole).toString() : QString();
    }
    updateButtons();
}

void SessionManagerDialog::onNewClicked()
{
    m_selectedRecordId.clear();
    done(NewSessionAction);
}

void SessionManagerDialog::onOpenClicked()
{
    if (m_selectedRecordId.isEmpty())
        return;
    done(OpenRecordAction);
}

void SessionManagerDialog::onDeleteClicked()
{
    if (!m_manager || m_selectedRecordId.isEmpty())
        return;
    const int row = m_table->currentRow();
    const QString title = row >= 0 && m_table->item(row, 0)
        ? m_table->item(row, 0)->text() : m_selectedRecordId;
    const auto reply = QMessageBox::question(
        this, tr("删除会话记录"),
        tr("确定要删除历史会话记录“%1”吗？\n仅删除历史记录，不会关闭当前已打开的会话。")
            .arg(title),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reply != QMessageBox::Yes)
        return;

    QString error;
    if (!m_manager->removeRecord(m_selectedRecordId, &error)) {
        QMessageBox::warning(this, tr("删除会话记录失败"),
                             error.isEmpty() ? tr("未知错误") : error);
        return;
    }
    refresh();
}
