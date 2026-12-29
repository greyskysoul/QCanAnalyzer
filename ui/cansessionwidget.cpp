#include "cansessionwidget.h"
#include "dbcstatusicons.h"
#include "framesignaldialog.h"
#include "ui_cansessionwidget.h"
#include <QEvent>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QScrollBar>
#include <QApplication>
#include <QScreen>
#include <QSignalBlocker>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QMessageBox>
#include <QTextStream>
#include <QDateTime>
#include <QFont>
#include <QIcon>
#include <QPlainTextEdit>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QToolButton>
#include <QUuid>
#include "qhexedit.h"

namespace {

class CenteredIconDelegate final : public QStyledItemDelegate
{
public:
    explicit CenteredIconDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent)
    {
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        QStyleOptionViewItem backgroundOption(option);
        backgroundOption.icon = QIcon();
        backgroundOption.text.clear();
        backgroundOption.features &= ~QStyleOptionViewItem::HasDecoration;
        QStyle *style = option.widget ? option.widget->style() : QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem, &backgroundOption,
                           painter, option.widget);

        const QIcon icon = qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
        if (icon.isNull())
            return;

        QSize iconSize = option.decorationSize;
        if (!iconSize.isValid() || iconSize.isEmpty())
            iconSize = QSize(18, 18);
        iconSize = icon.actualSize(iconSize);
        const QPoint topLeft(option.rect.center().x() - iconSize.width() / 2,
                             option.rect.center().y() - iconSize.height() / 2);
        icon.paint(painter, QRect(topLeft, iconSize), Qt::AlignCenter,
                   QIcon::Normal, QIcon::Off);
    }
};

QString buttonStyle(const char *background, const char *hover)
{
    return QStringLiteral(
        "QPushButton { font-weight: bold; border-radius: 3px; padding: 4px 10px;"
        " background-color: %1; color: white; }"
        "QPushButton:hover { background-color: %2; }")
        .arg(QString::fromLatin1(background), QString::fromLatin1(hover));
}

const char *const kGreen      = "#4CAF50";
const char *const kGreenHover = "#45a049";
const char *const kRed        = "#f44336";
const char *const kRedHover   = "#d32f2f";
const char *const kBlue       = "#2196F3";
const char *const kBlueHover  = "#0b7dda";
const char *const kGray       = "#607d8b";
const char *const kGrayHover  = "#455a64";

} // namespace

CanSessionWidget::CanSessionWidget(int sessionId, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CanSessionWidget)
    , m_sessionId(sessionId)
{
    m_dbcMonitorTimer = new QTimer(this);
    m_dbcMonitorTimer->setInterval(kDbcMonitorIntervalMs);
    connect(m_dbcMonitorTimer, &QTimer::timeout,
            this, &CanSessionWidget::onDbcMonitorTick);

    m_dbcHighlightTimer = new QTimer(this);
    m_dbcHighlightTimer->setSingleShot(true);
    m_dbcHighlightTimer->setInterval(kDbcHighlightMs);
    connect(m_dbcHighlightTimer, &QTimer::timeout,
            this, &CanSessionWidget::clearDbcHighlight);

    m_monotonic.start();
    m_viewId = QUuid::createUuid().toString(QUuid::WithoutBraces);

    ui->setupUi(this);
    setupUi();

    m_frameTimer = new QTimer(this);
    m_frameTimer->setSingleShot(false);
    connect(m_frameTimer, &QTimer::timeout, this, &CanSessionWidget::onSendOneFrame);

    m_dbcRecomputeTimer = new QTimer(this);
    m_dbcRecomputeTimer->setSingleShot(true);
    connect(m_dbcRecomputeTimer, &QTimer::timeout,
            this, &CanSessionWidget::onDbcRecomputeTimeout);

    setWindowTitle(QString("CAN Session %1").arg(sessionId));
}

CanSessionWidget::~CanSessionWidget()
{
    // 连接由 CanConnectionManager 共享管理；析构只停止本视图的发送定时器。
    // 先断开连接信号：QObject::destroyed 会触发最后的订阅者自动解除订阅，
    // 共享连接随之关闭并广播 closed，此时不能再回调正在销毁的视图控件。
    if (m_connection) {
        disconnect(m_connection, nullptr, this, nullptr);
        m_connection = nullptr;
    }
    m_frameTimer->stop();
    delete ui;
}

void CanSessionWidget::setupUi()
{
    qreal scale = QApplication::primaryScreen()->devicePixelRatio();

    ui->deviceLabel->setStyleSheet("font-weight:bold; color:#2c3e50;");
    ui->deviceLabel->setMinimumWidth(qRound(120 * scale));

    ui->baudCombo->addItems({"1M", "800K", "500K", "250K", "125K", "100K", "50K", "20K", "10K", "5K"});
    ui->baudCombo->setCurrentText("500K");

    // 数据域波特率项由枚举派生，避免与 dataBaudRateString() 的字符串脱节
    for (CanDataBaudRate r : selectableDataBaudRates())
        ui->dataBaudCombo->addItem(dataBaudRateString(r));
    ui->dataBaudCombo->setCurrentText(dataBaudRateString(CanDataBaudRate::BR_2M));
    ui->dataBaudLabel->setVisible(false);
    ui->dataBaudCombo->setVisible(false);

    ui->connectBtn->setFixedWidth(qRound(70 * scale));
    ui->connectBtn->setStyleSheet(buttonStyle(kGreen, kGreenHover));
    // V2 的连接生命周期由共享 CanConnection 管理；视图不提供单独的硬件连接开关。
    ui->connectBtn->setVisible(false);
    ui->baudCombo->setEnabled(false);
    ui->dataBaudCombo->setEnabled(false);

    ui->statusLabel->setStyleSheet("color:gray; font-weight:bold;");
    ui->statusLabel->setMinimumWidth(qRound(120 * scale));

    ui->rxTable->horizontalHeader()->setSectionResizeMode(ColTime, QHeaderView::Fixed);
    ui->rxTable->horizontalHeader()->resizeSection(ColTime, 100);
    ui->rxTable->horizontalHeader()->setSectionResizeMode(ColDir, QHeaderView::Fixed);
    ui->rxTable->horizontalHeader()->resizeSection(ColDir, 50);
    ui->rxTable->horizontalHeader()->setSectionResizeMode(ColId, QHeaderView::Fixed);
    ui->rxTable->horizontalHeader()->resizeSection(ColId, 100);
    ui->rxTable->horizontalHeader()->setSectionResizeMode(ColDbc, QHeaderView::Fixed);
    ui->rxTable->horizontalHeader()->resizeSection(ColDbc, 40);
    ui->rxTable->setItemDelegateForColumn(
        ColDbc, new CenteredIconDelegate(ui->rxTable));
    ui->rxTable->horizontalHeader()->setSectionResizeMode(ColCh, QHeaderView::Fixed);
    ui->rxTable->horizontalHeader()->resizeSection(ColCh, 45);
    ui->rxTable->horizontalHeader()->setSectionResizeMode(ColType, QHeaderView::Fixed);
    ui->rxTable->horizontalHeader()->resizeSection(ColType, 60);
    ui->rxTable->horizontalHeader()->setSectionResizeMode(ColDlc, QHeaderView::Fixed);
    ui->rxTable->horizontalHeader()->resizeSection(ColDlc, 45);
    ui->rxTable->horizontalHeader()->setSectionResizeMode(ColData, QHeaderView::Stretch);
    ui->rxTable->horizontalHeader()->setStretchLastSection(false);
    ui->rxTable->verticalHeader()->setDefaultSectionSize(24);
    ui->rxTable->setIconSize(QSize(18, 18));
    ui->rxTable->setColumnHidden(ColDbc, true);

    ui->saveBtn->setFixedWidth(qRound(55 * scale));
    ui->saveBtn->setStyleSheet(buttonStyle(kGray, kGrayHover));
    connect(ui->saveBtn, &QPushButton::clicked, this, &CanSessionWidget::onSaveClicked);

    ui->clearBtn->setFixedWidth(qRound(55 * scale));
    ui->clearBtn->setStyleSheet(buttonStyle(kGray, kGrayHover));
    connect(ui->clearBtn, &QPushButton::clicked, this, &CanSessionWidget::onClearClicked);

    ui->sendIdEdit->setMaximumWidth(qRound(100 * scale));
    ui->sendTypeCombo->addItem(tr("标准数据帧"));
    ui->sendTypeCombo->addItem(tr("扩展数据帧"));
    ui->sendTypeCombo->addItem(tr("远程帧"));
    ui->sendDlcSpin->setRange(0, 8);
    ui->sendDlcSpin->setValue(8);
    ui->sendDlcSpin->setFixedWidth(qRound(55 * scale));

    // 用 QHexEdit 替换 .ui 中的占位控件
    m_sendDataEdit = new QHexEdit(this);
    m_sendDataEdit->setOverwriteMode(true);
    m_sendDataEdit->setReadOnly(false);
    m_sendDataEdit->setAddressArea(true);
    m_sendDataEdit->setAddressWidth(2);
    m_sendDataEdit->setAsciiArea(true);
    m_sendDataEdit->setBytesPerLine(8);
    m_sendDataEdit->setHexCaps(true);
    if (scale > 1.0f)
        m_sendDataEdit->setFixedWidth(qRound(155 * scale));
    else
        m_sendDataEdit->setFixedWidth(305);
    m_sendDataEdit->setData(QByteArray(8, '\0'));
    ui->txDataLayout->removeWidget(ui->sendDataEditHolder);
    ui->sendDataEditHolder->hide();
    ui->txDataLayout->insertWidget(1, m_sendDataEdit);

    connect(ui->sendDlcSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &CanSessionWidget::onSendDlcChanged);

    ui->sendChanCombo->setFixedWidth(qRound(60 * scale));
    connect(ui->sendChanCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &CanSessionWidget::onSendChannelChanged);

    // 0 = 最快 (1ms 定时器)，>0 = 每帧间隔 N ms
    ui->sendPeriodSpin->setRange(0, 10000);
    ui->sendPeriodSpin->setValue(0);
    ui->sendPeriodSpin->setSpecialValueText(tr("最快"));
    ui->sendPeriodSpin->setSuffix(tr(" ms"));

    ui->sendFrameCountSpin->setMinimum(1);
    ui->sendFrameCountSpin->setMaximum(999999);
    ui->sendFrameCountSpin->setValue(1);
    ui->sendFrameCountSpin->setFixedWidth(qRound(70 * scale));

    ui->sendBtn->setFixedWidth(qRound(80 * scale));
    ui->sendBtn->setStyleSheet(buttonStyle(kBlue, kBlueHover));
    connect(ui->sendBtn, &QPushButton::clicked, this, &CanSessionWidget::onSendClicked);

    ui->splitter->setStretchFactor(0, 3);
    ui->splitter->setStretchFactor(1, 1);

    connect(ui->dbcSelectBtn, &QPushButton::clicked,
            this, &CanSessionWidget::onDbcSelectClicked);
    connect(ui->dbcReloadBtn, &QPushButton::clicked,
            this, &CanSessionWidget::onDbcReloadClicked);
    connect(ui->dbcUnloadBtn, &QPushButton::clicked,
            this, &CanSessionWidget::onDbcUnloadClicked);

    ui->dbcDiagnosticsEdit->setVisible(false);
    ui->dbcDiagnosticsToggleBtn->setArrowType(Qt::RightArrow);
    connect(ui->dbcDiagnosticsToggleBtn, &QToolButton::toggled,
            this, &CanSessionWidget::onDbcDiagnosticsToggled);

    ui->dbcSignalTree->header()->setStretchLastSection(false);
    ui->dbcSignalTree->header()->setSectionResizeMode(SigName, QHeaderView::Interactive);
    ui->dbcSignalTree->header()->resizeSection(SigName, 170);
    ui->dbcSignalTree->header()->setSectionResizeMode(SigId, QHeaderView::Fixed);
    ui->dbcSignalTree->header()->resizeSection(SigId, 130);
    ui->dbcSignalTree->header()->setSectionResizeMode(SigValue, QHeaderView::Interactive);
    ui->dbcSignalTree->header()->resizeSection(SigValue, 90);
    ui->dbcSignalTree->header()->setSectionResizeMode(SigUnit, QHeaderView::ResizeToContents);
    ui->dbcSignalTree->header()->setSectionResizeMode(SigUpdated, QHeaderView::Fixed);
    ui->dbcSignalTree->header()->resizeSection(SigUpdated, 95);
    ui->dbcSignalTree->header()->setSectionResizeMode(SigDetail, QHeaderView::Stretch);
    ui->dbcSignalTree->header()->setSectionResizeMode(SigState, QHeaderView::Fixed);
    ui->dbcSignalTree->header()->resizeSection(SigState, 85);
    ui->dbcSignalTree->setSortingEnabled(false);
    connect(ui->dbcSignalSearchEdit, &QLineEdit::textChanged,
            this, &CanSessionWidget::onDbcSignalSearchChanged);

    ui->dbcHistoryTable->horizontalHeader()->setStretchLastSection(false);
    ui->dbcHistoryTable->horizontalHeader()->setSectionResizeMode(HistTime, QHeaderView::Fixed);
    ui->dbcHistoryTable->horizontalHeader()->resizeSection(HistTime, 100);
    ui->dbcHistoryTable->horizontalHeader()->setSectionResizeMode(HistDir, QHeaderView::Fixed);
    ui->dbcHistoryTable->horizontalHeader()->resizeSection(HistDir, 50);
    ui->dbcHistoryTable->horizontalHeader()->setSectionResizeMode(HistId, QHeaderView::Fixed);
    ui->dbcHistoryTable->horizontalHeader()->resizeSection(HistId, 100);
    ui->dbcHistoryTable->horizontalHeader()->setSectionResizeMode(HistDbc, QHeaderView::Fixed);
    ui->dbcHistoryTable->horizontalHeader()->resizeSection(HistDbc, 40);
    ui->dbcHistoryTable->setItemDelegateForColumn(
        HistDbc, new CenteredIconDelegate(ui->dbcHistoryTable));
    ui->dbcHistoryTable->horizontalHeader()->setSectionResizeMode(HistName, QHeaderView::Interactive);
    ui->dbcHistoryTable->horizontalHeader()->resizeSection(HistName, 120);
    ui->dbcHistoryTable->horizontalHeader()->setSectionResizeMode(HistDlc, QHeaderView::Fixed);
    ui->dbcHistoryTable->horizontalHeader()->resizeSection(HistDlc, 45);
    ui->dbcHistoryTable->horizontalHeader()->setSectionResizeMode(HistData, QHeaderView::Stretch);
    ui->dbcHistoryTable->verticalHeader()->setDefaultSectionSize(22);
    ui->dbcHistoryTable->setIconSize(QSize(18, 18));
    ui->dbcHistoryTable->setSortingEnabled(false);
    connect(ui->dbcHistoryTable, &QTableWidget::itemDoubleClicked,
            this, &CanSessionWidget::onHistoryMessageDoubleClicked);
    connect(ui->rxTable, &QTableWidget::itemDoubleClicked,
            this, &CanSessionWidget::onRawFrameDoubleClicked);

    ui->dbcSplitter->setStretchFactor(0, 3);
    ui->dbcSplitter->setStretchFactor(1, 2);
    ui->dbcSplitter->setSizes(QList<int>{360, 220});
    updateHistoryCountLabel();

    connect(ui->filterIdEdit, &QLineEdit::textChanged,
            this, &CanSessionWidget::onFilterChanged);
    connect(ui->filterPassChk, &QCheckBox::toggled,
            this, &CanSessionWidget::onFilterChanged);
    onFilterChanged();
    updateDbcUi();
    updateDbcColumnVisibility();
}

void CanSessionWidget::bindConnection(CanConnection *connection, const QString &viewTitle)
{
    if (m_connection)
        disconnect(m_connection, nullptr, this, nullptr);

    m_connection = connection;
    setViewTitle(viewTitle);
    if (!connection) {
        updateUiState(false);
        return;
    }

    m_endpoint = connection->endpoint();
    m_params = connection->params();
    m_adapterType = m_endpoint.adapterType;
    m_currentChannel = m_endpoint.channel;

    // 计算逻辑通道号（用于显示）：PCAN channel 是 16 位 handle，取低 4 位
    if (m_adapterType == static_cast<int>(CanAdapterType::PCAN))
        m_channelIndex = m_currentChannel & 0x0F;
    else
        m_channelIndex = m_currentChannel;

    setCanFdEnabled(m_params.dataBaud != CanDataBaudRate::None);
    setBaudRateText(baudRateString(m_params.baud));
    if (m_params.dataBaud != CanDataBaudRate::None)
        setDataBaudRate(m_params.dataBaud);

    CanInterface *iface = adapter();
#ifdef Q_OS_LINUX
    if (m_adapterType == static_cast<int>(CanAdapterType::SocketCAN)) {
        ui->deviceLabel->setText(tr("SocketCAN (请用 ip link 命令设置波特率)"));
    } else if (iface) {
        ui->deviceLabel->setText(iface->adapterName());
    }
#else
    if (iface)
        ui->deviceLabel->setText(iface->adapterName());
#endif

    connect(connection, &CanConnection::frameReceived,
            this, &CanSessionWidget::onMessageReceived);
    connect(connection, &CanConnection::frameTransmitted,
            this, &CanSessionWidget::onTransmittedFrame);
    connect(connection, &CanConnection::errorOccurred,
            this, &CanSessionWidget::onConnectionError);
    connect(connection, &CanConnection::connectionLost,
            this, &CanSessionWidget::onConnectionLost);
    connect(connection, &CanConnection::opened,
            this, &CanSessionWidget::onConnectionOpened);
    connect(connection, &CanConnection::closed,
            this, &CanSessionWidget::onConnectionClosed);

    updateUiState(connection->isOpen());
    if (connection->isOpen()) {
        refreshSendChannelCombo();
        updateChannelCheckboxes();
    }
}

QString CanSessionWidget::activeDbcPath() const
{
    return m_dbc ? m_dbc->filePath() : QString();
}

bool CanSessionWidget::loadDbcFile(const QString &filePath, QString *error)
{
    const QString requested = filePath.trimmed();
    DbcLoadResult loadResult;
    std::unique_ptr<DbcDatabase> database =
        DbcDatabase::load(requested, &loadResult);

    if (!database) {
        if (error)
            *error = loadResult.error;
        if (!m_dbc) {
            // 没有可保留的旧 DBC 时记住失败路径以便“重新加载”重试；
            // raw 页面和已收到的历史行不受影响。
            m_dbcAttemptPath = requested.isEmpty()
                ? QString()
                : QFileInfo(requested).absoluteFilePath();
            m_dbcLastError = loadResult.error;
            updateDbcUi();
            updateDbcColumnVisibility();
        }
        // 已有 active DBC 时原子保留旧对象、旧定义列表与旧 raw 状态。
        return false;
    }

    m_dbc = std::move(database);
    m_dbcAttemptPath.clear();
    m_dbcLastError.clear();
    if (error)
        error->clear();

    resetDbcMonitor();
    updateDbcUi();
    setDbcDiagnosticsExpanded(!m_dbc->warnings().isEmpty());
    updateDbcColumnVisibility();
    restartDbcRecompute();
    return true;
}

bool CanSessionWidget::reloadDbc(QString *error)
{
    const QString target = m_dbc ? m_dbc->filePath() : m_dbcAttemptPath;
    if (target.isEmpty()) {
        if (error)
            *error = tr("没有可重新加载的 DBC 文件");
        return false;
    }
    return loadDbcFile(target, error);
}

void CanSessionWidget::unloadDbc()
{
    m_dbc.reset();
    m_dbcAttemptPath.clear();
    m_dbcLastError.clear();
    if (m_dbcRecomputeTimer)
        m_dbcRecomputeTimer->stop();
    m_dbcRecomputeRow = 0;
    for (RowRecord &record : m_rowRecords)
        record.decode = DbcDecodeResult();
    for (int row = 0; row < ui->rxTable->rowCount(); ++row) {
        if (QTableWidgetItem *item = ui->rxTable->item(row, ColDbc)) {
            item->setText(QString());
            item->setIcon(QIcon());
            item->setToolTip(QString());
            item->setData(Qt::UserRole, QVariant());
            item->setData(Qt::AccessibleTextRole, QVariant());
            item->setData(Qt::AccessibleDescriptionRole, QVariant());
        }
    }
    resetDbcMonitor();
    clearHistoryDbcColumns();
    updateDbcUi();
    updateDbcColumnVisibility();
}

void CanSessionWidget::setViewTitle(const QString &title)
{
    m_viewTitle = title;
    setWindowTitle(title);
}

void CanSessionWidget::setViewId(const QString &viewId)
{
    const QString trimmed = viewId.trimmed();
    if (!trimmed.isEmpty())
        m_viewId = trimmed;
}

SessionViewConfig CanSessionWidget::viewConfig() const
{
    SessionViewConfig config;
    config.viewId = m_viewId;
    config.endpoint = m_endpoint;
    config.params = m_params;
    config.viewTitle = m_viewTitle;
    config.dbcPath = activeDbcPath();
    config.autoScroll = ui->autoScrollChk->isChecked();
    config.filter.passAll = ui->filterPassChk->isChecked();
    config.filter.idText = ui->filterIdEdit->text();
    config.filter.channelEnabled = m_channelEnabled;
    for (const QCheckBox *chk : m_channelChks) {
        bool ok = false;
        const int channel = chk->property("canChannel").toInt(&ok);
        if (ok)
            config.filter.channelEnabled.insert(channel, chk->isChecked());
    }
    config.dbcSplitterSizes = ui->dbcSplitter->sizes();
    return config;
}

void CanSessionWidget::applyViewConfig(const SessionViewConfig &config)
{
    {
        const QSignalBlocker passBlocker(ui->filterPassChk);
        const QSignalBlocker idBlocker(ui->filterIdEdit);
        ui->filterPassChk->setChecked(config.filter.passAll);
        ui->filterIdEdit->setText(config.filter.idText);
    }
    onFilterChanged();

    ui->autoScrollChk->setChecked(config.autoScroll);
    if (config.dbcSplitterSizes.size() >= 2)
        ui->dbcSplitter->setSizes(config.dbcSplitterSizes);

    m_channelEnabled = config.filter.channelEnabled;
    for (QCheckBox *chk : m_channelChks) {
        bool ok = false;
        const int channel = chk->property("canChannel").toInt(&ok);
        if (!ok || !m_channelEnabled.contains(channel))
            continue;
        const QSignalBlocker blocker(chk);
        chk->setChecked(m_channelEnabled.value(channel));
    }
}

bool CanSessionWidget::isConnected() const
{
    return m_connection && m_connection->isOpen();
}

CanInterface *CanSessionWidget::adapter() const
{
    return m_connection ? m_connection->adapter() : nullptr;
}

void CanSessionWidget::refreshSendChannelCombo()
{
    ui->sendChanCombo->blockSignals(true);
    ui->sendChanCombo->clear();

    CanInterface *iface = adapter();
    if (!iface || !iface->isOpen()) {
        ui->sendChanCombo->setEnabled(false);
        ui->sendChanCombo->blockSignals(false);
        return;
    }

    QList<int> channels = iface->availableSendChannels();
    int currentCh = iface->currentSendChannel();

    for (int ch : channels) {
        ui->sendChanCombo->addItem(tr("CH%1").arg(ch), ch);
        if (ch == currentCh)
            ui->sendChanCombo->setCurrentIndex(ui->sendChanCombo->count() - 1);
    }

    ui->sendChanCombo->setEnabled(channels.size() > 1);
    ui->sendChanCombo->blockSignals(false);
}

void CanSessionWidget::onSendChannelChanged(int index)
{
    CanInterface *iface = adapter();
    if (!iface || index < 0) return;
    int ch = ui->sendChanCombo->itemData(index).toInt();
    iface->setSendChannel(ch);
    m_channelIndex = ch;
}

void CanSessionWidget::onConnectionError(const QString &err)
{
    QString shortErr = err;
    if (shortErr.length() > 50)
        shortErr = shortErr.left(47) + "...";
    ui->statusLabel->setText(tr("⚠ %1").arg(shortErr));
    ui->statusLabel->setToolTip(err);
    ui->statusLabel->setStyleSheet("color:orange; font-weight:bold;");
}

void CanSessionWidget::onConnectionLost(const QString &error)
{
    stopSending();
    updateUiState(false);
    ui->statusLabel->setText(tr("⚠ 设备已断开"));
    ui->statusLabel->setToolTip(error);
    ui->statusLabel->setStyleSheet("color:red; font-weight:bold;");
}

void CanSessionWidget::onConnectionOpened()
{
    if (!m_connection)
        return;
    updateUiState(true);
    refreshSendChannelCombo();
    updateChannelCheckboxes();
}

void CanSessionWidget::onConnectionClosed()
{
    if (!m_connection)
        return;
    if (m_connection->isLost())
        return; // onConnectionLost 已设置红色断线提示
    updateUiState(false);
}

void CanSessionWidget::updateUiState(bool connected)
{
    // 连接参数属于共享 CanConnection，视图内永远只读。
    ui->baudCombo->setEnabled(false);
    ui->dataBaudCombo->setEnabled(false);
    ui->canFdChk->setEnabled(false);
    ui->connectBtn->setVisible(false);

    if (connected) {
        CanInterface *iface = adapter();
        ui->statusLabel->setText(tr("● 已连接"));
        ui->statusLabel->setToolTip("");
        ui->statusLabel->setStyleSheet("color:green; font-weight:bold;");
        ui->sendChanCombo->setEnabled(iface && iface->availableSendChannels().size() > 1);
    } else {
        ui->statusLabel->setText(tr("未连接"));
        ui->statusLabel->setToolTip("");
        ui->statusLabel->setStyleSheet("color:gray; font-weight:bold;");
        ui->sendChanCombo->clear();
        ui->sendChanCombo->setEnabled(false);

        qDeleteAll(m_channelChks);
        m_channelChks.clear();
    }
}

void CanSessionWidget::updateChannelCheckboxes()
{
    qDeleteAll(m_channelChks);
    m_channelChks.clear();

    CanInterface *iface = adapter();
    if (!iface || !iface->isOpen()) return;

    QList<int> channels = iface->availableSendChannels();
    for (int ch : channels) {
        auto *chk = new QCheckBox(tr("CH%1").arg(ch));
        chk->setChecked(m_channelEnabled.value(ch, true));
        chk->setToolTip(tr("通道 %1").arg(ch));
        chk->setProperty("canChannel", ch);
        connect(chk, &QCheckBox::toggled, this, [this, ch](bool checked) {
            m_channelEnabled.insert(ch, checked);
        });
        m_channelChks.append(chk);
        ui->channelChkLayout->addWidget(chk);
    }
    ui->channelChkLayout->setAlignment(Qt::AlignLeft);
    ui->channelChkLayout->addStretch();
}

void CanSessionWidget::onSendClicked()
{
    if (!m_connection || !m_connection->isOpen()) return;

    if (m_sending) {
        stopSending();
        return;
    }

    prepareAndStartSend();
}

void CanSessionWidget::prepareAndStartSend()
{
    if (!m_connection || !m_connection->isOpen()) return;
    CanInterface *iface = adapter();
    if (!iface) return;

    QByteArray rawData = m_sendDataEdit->data();
    int dataLen = qMin(rawData.size(), 64);

    // setData 会清除 QHexEdit 的 modified 高亮
    m_sendDataEdit->setData(rawData);

    m_pendingMsg = CanMessage();
    m_pendingMsg.direction = CanDirection::Tx;
    if (iface->currentSendChannel() >= 0)
        m_pendingMsg.channel = iface->currentSendChannel();
    else
        m_pendingMsg.channel = m_channelIndex;

    QString idText = ui->sendIdEdit->text().trimmed();
    bool ok = false;
    if (idText.startsWith("0x", Qt::CaseInsensitive))
        m_pendingMsg.id = idText.mid(2).toUInt(&ok, 16);
    else
        m_pendingMsg.id = idText.toUInt(&ok, 16);
    if (!ok) m_pendingMsg.id = 0x123;

    int typeIdx = ui->sendTypeCombo->currentIndex();
    if (typeIdx == 0) m_pendingMsg.type = CanFrameType::StandardData;
    else if (typeIdx == 1) m_pendingMsg.type = CanFrameType::ExtendedData;
    else m_pendingMsg.type = CanFrameType::Remote;

    int maxDlc = m_isCanFd ? 64 : 8;
    m_pendingMsg.dlc = static_cast<uint8_t>(qMin(qMax(dataLen, ui->sendDlcSpin->value()), maxDlc));
    m_pendingMsg.isFd = m_isCanFd && (m_pendingMsg.dlc > 8);
    // CAN FD 只允许 0~8/12/16/20/24/32/48/64 这些长度
    if (m_pendingMsg.isFd)
        m_pendingMsg.dlc = static_cast<uint8_t>(canFdSnapLen(m_pendingMsg.dlc));

    for (int i = 0; i < dataLen; ++i)
        m_pendingMsg.data[i] = static_cast<uint8_t>(rawData[i]);

    m_frameRemaining = ui->sendFrameCountSpin->value();
    m_sending = true;

    int intervalMs = qMax(ui->sendPeriodSpin->value(), 1);

    // 单帧 + 最快模式不必切换成“停止”，避免按钮一闪而过
    if (m_frameRemaining > 1 || intervalMs > 1)
        updateSendButtonState(true);

    m_frameTimer->start(intervalMs);
}

void CanSessionWidget::onSendOneFrame()
{
    if (!m_sending || m_frameRemaining <= 0 || !m_connection || !m_connection->isOpen()) {
        stopSending();
        return;
    }

    m_pendingMsg.timestamp = QDateTime::currentDateTime();

    // 成功发送由共享连接统一生成一个 TX 事件并广播；本视图通过
    // onTransmittedFrame() 插入表格，不能在这里重复插入。
    m_connection->sendMessage(m_pendingMsg);

    if (--m_frameRemaining <= 0)
        stopSending();
}

void CanSessionWidget::stopSending()
{
    m_frameTimer->stop();
    m_sending = false;
    m_frameRemaining = 0;

    if (m_sendUiActive)
        updateSendButtonState(false);
}

void CanSessionWidget::updateSendButtonState(bool sending)
{
    m_sendUiActive = sending;

    const qreal scale = QApplication::primaryScreen()->devicePixelRatio();

    ui->sendBtn->setText(sending ? tr("停止") : tr("发送"));
    ui->sendBtn->setStyleSheet(sending ? buttonStyle(kRed, kRedHover)
                                       : buttonStyle(kBlue, kBlueHover));
    ui->sendBtn->setFixedWidth(qRound(80 * scale));

    const bool editable = !sending;
    ui->sendIdEdit->setEnabled(editable);
    ui->sendTypeCombo->setEnabled(editable);
    ui->sendDlcSpin->setEnabled(editable);
    m_sendDataEdit->setEnabled(editable);
    ui->sendFrameCountSpin->setEnabled(editable);
    ui->sendPeriodSpin->setEnabled(editable);
    CanInterface *iface = adapter();
    ui->sendChanCombo->setEnabled(editable && iface
                                  && iface->availableSendChannels().size() > 1);
}

void CanSessionWidget::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::LanguageChange) {
        ui->retranslateUi(this);
        retranslateDynamicUi();
    }
    QWidget::changeEvent(event);
}

void CanSessionWidget::retranslateDynamicUi()
{
    // retranslateUi 会清空代码填充的下拉框内容，需要重建
    int typeIdx = ui->sendTypeCombo->currentIndex();
    ui->sendTypeCombo->clear();
    ui->sendTypeCombo->addItem(tr("标准数据帧"));
    ui->sendTypeCombo->addItem(tr("扩展数据帧"));
    ui->sendTypeCombo->addItem(tr("远程帧"));
    ui->sendTypeCombo->setCurrentIndex(typeIdx);

    ui->sendPeriodSpin->setSpecialValueText(tr("最快"));
    ui->sendPeriodSpin->setSuffix(tr(" ms"));

    // 设备名（retranslateUi 会重置为 .ui 中的 “—”），以及 CAN-FD 时的波特率标签
#ifdef Q_OS_LINUX
    if (m_adapterType == static_cast<int>(CanAdapterType::SocketCAN))
        ui->deviceLabel->setText(tr("SocketCAN (请用 ip link 命令设置波特率)"));
    else if (adapter())
        ui->deviceLabel->setText(adapter()->adapterName());
#else
    if (adapter())
        ui->deviceLabel->setText(adapter()->adapterName());
#endif
    if (m_isCanFd)
        ui->connBaudPrefixLabel->setText(tr("仲裁域:"));

    if (m_connection && m_connection->isLost()) {
        updateUiState(false);
        ui->statusLabel->setText(tr("⚠ 设备已断开"));
        ui->statusLabel->setStyleSheet("color:red; font-weight:bold;");
    } else {
        updateUiState(m_connection && m_connection->isOpen());
    }
    updateSendButtonState(m_sendUiActive);
    updateDbcUi();
    refreshDbcMonitorTexts();
    updateHistoryCountLabel();
}

void CanSessionWidget::onClearClicked()
{
    if (m_dbcRecomputeTimer)
        m_dbcRecomputeTimer->stop();
    m_dbcRecomputeRow = 0;
    m_rowRecords.clear();
    ui->rxTable->setRowCount(0);
    ui->dbcHistoryTable->setRowCount(0);
    m_rxCount = 0;
    m_txCount = 0;
    updateStats();
    updateHistoryCountLabel();
}

void CanSessionWidget::onSaveClicked()
{
    if (ui->rxTable->rowCount() == 0) return;

    QString defaultName = QString("can_log_%1.csv")
        .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
    QString filePath = QFileDialog::getSaveFileName(
        this, tr("保存 CAN 报文"), defaultName,
        "CSV 文件 (*.csv);;所有文件 (*)");

    if (filePath.isEmpty()) return;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;

    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << QChar(0xFEFF);

    QStringList headers;
    for (int col = 0; col < ui->rxTable->columnCount(); ++col) {
        if (!ui->rxTable->isColumnHidden(col))
            headers << ui->rxTable->horizontalHeaderItem(col)->text();
    }
    out << headers.join(",") << "\n";

    for (int row = 0; row < ui->rxTable->rowCount(); ++row) {
        bool firstColumn = true;
        for (int col = 0; col < ui->rxTable->columnCount(); ++col) {
            if (ui->rxTable->isColumnHidden(col))
                continue;
            if (!firstColumn) out << ",";
            firstColumn = false;
            auto *item = ui->rxTable->item(row, col);
            if (item) {
                QString text = item->text();
                if (col == ColDbc)
                    text = item->data(Qt::AccessibleTextRole).toString();
                if (col == ColData && !text.isEmpty())
                    out << "\"" << text << "\"";
                else
                    out << text;
            }
        }
        out << "\n";
    }

    file.close();
}

// ─── DBC 生命周期与四态显示 ───────────────────────────────────

void CanSessionWidget::onDbcSelectClicked()
{
    QString startDir = QDir::homePath();
    if (m_dbc)
        startDir = QFileInfo(m_dbc->filePath()).absolutePath();
    else if (!m_dbcAttemptPath.isEmpty())
        startDir = QFileInfo(m_dbcAttemptPath).absolutePath();

    const QString filePath = QFileDialog::getOpenFileName(
        this, tr("选择 DBC 文件"), startDir,
        tr("DBC 文件 (*.dbc);;所有文件 (*)"));
    if (filePath.isEmpty())
        return;

    QString error;
    if (!loadDbcFile(filePath, &error)) {
        QMessageBox::warning(this, tr("DBC 加载失败"),
                             tr("无法启用该 DBC 文件：\n%1\n\n%2")
                                 .arg(QDir::toNativeSeparators(filePath),
                                      error.isEmpty() ? tr("未知错误") : error));
    }
}

void CanSessionWidget::onDbcReloadClicked()
{
    const QString target = m_dbc ? m_dbc->filePath() : m_dbcAttemptPath;
    QString error;
    if (!reloadDbc(&error)) {
        QMessageBox::warning(this, tr("DBC 加载失败"),
                             tr("无法重新加载 DBC 文件：\n%1\n\n%2")
                                 .arg(QDir::toNativeSeparators(target),
                                      error.isEmpty() ? tr("未知错误") : error));
    }
}

void CanSessionWidget::onDbcUnloadClicked()
{
    unloadDbc();
}

void CanSessionWidget::updateDbcUi()
{
    if (m_dbc) {
        const QString nativePath = QDir::toNativeSeparators(m_dbc->filePath());
        ui->dbcPathEdit->setText(nativePath);
        ui->dbcPathEdit->setToolTip(nativePath);

        QString summary = tr("已加载 %1 个报文、%2 个信号")
                              .arg(m_dbc->messageCount())
                              .arg(m_dbc->signalCount());
        if (!m_dbc->warnings().isEmpty())
            summary += tr("，%1 条文件级警告").arg(m_dbc->warnings().size());
        ui->dbcStatusLabel->setText(summary);
        ui->dbcStatusLabel->setToolTip(QString());
        ui->dbcStatusLabel->setStyleSheet("color:#2c3e50;");

        ui->dbcContentStack->setCurrentWidget(ui->dbcActivePage);
        ui->dbcReloadBtn->setEnabled(true);
        ui->dbcUnloadBtn->setEnabled(true);

        if (m_dbc->warnings().isEmpty()) {
            ui->dbcDiagnosticsEdit->setPlainText(tr("无文件级诊断"));
        } else {
            QStringList lines;
            for (const QString &warning : m_dbc->warnings())
                lines.append(QStringLiteral("• ") + warning);
            ui->dbcDiagnosticsEdit->setPlainText(lines.join(QLatin1Char('\n')));
        }
        updateDbcDiagnosticsToggle();
        return;
    }

    ui->dbcContentStack->setCurrentWidget(ui->dbcEmptyPage);
    ui->dbcUnloadBtn->setEnabled(false);
    ui->dbcDiagnosticsEdit->clear();

    if (!m_dbcAttemptPath.isEmpty()) {
        const QString nativePath = QDir::toNativeSeparators(m_dbcAttemptPath);
        ui->dbcPathEdit->setText(nativePath);
        ui->dbcPathEdit->setToolTip(nativePath);
        ui->dbcStatusLabel->setText(tr("DBC 加载失败"));
        ui->dbcStatusLabel->setToolTip(m_dbcLastError);
        ui->dbcStatusLabel->setStyleSheet("color:#b71c1c; font-weight:bold;");
        ui->dbcReloadBtn->setEnabled(true);
        ui->dbcEmptyLabel->setText(
            tr("无法加载 DBC：\n%1\n\n请重新选择 .dbc 文件，或点击“重新加载”重试；raw 页面仍可正常使用。")
                .arg(m_dbcLastError.isEmpty() ? tr("未知错误") : m_dbcLastError));
        ui->dbcEmptyLabel->setStyleSheet("color:#b71c1c;");
    } else {
        ui->dbcPathEdit->clear();
        ui->dbcPathEdit->setToolTip(QString());
        ui->dbcStatusLabel->setText(tr("未加载 DBC"));
        ui->dbcStatusLabel->setToolTip(QString());
        ui->dbcStatusLabel->setStyleSheet("color:gray;");
        ui->dbcReloadBtn->setEnabled(false);
        ui->dbcEmptyLabel->setText(
            tr("尚未加载 DBC\n\n选择 .dbc 文件后可查看定义与文件级诊断；raw 收发不受影响。"));
        ui->dbcEmptyLabel->setStyleSheet("color:#607d8b;");
    }
}

void CanSessionWidget::resetDbcMonitor()
{
    if (m_dbcHighlightTimer)
        m_dbcHighlightTimer->stop();
    m_dbcHighlightMessage = -1;
    m_dbcHighlightSignal = -1;
    m_dirtySignalKeys.clear();
    m_signalStates.clear();
    m_signalMessageItems.clear();
    m_signalNameIndex.clear();
    m_monitorMessageIndex.clear();

    ui->dbcSignalSearchEdit->blockSignals(true);
    ui->dbcSignalSearchEdit->clear();
    ui->dbcSignalSearchEdit->blockSignals(false);
    ui->dbcSignalTree->setUpdatesEnabled(false);
    ui->dbcSignalTree->clear();

    if (m_dbc) {
        const QVector<DbcMessageDefinition> &messages = m_dbc->messages();
        m_signalStates.resize(messages.size());
        m_signalMessageItems.reserve(messages.size());
        m_signalNameIndex.reserve(messages.size());
        for (int mi = 0; mi < messages.size(); ++mi) {
            const DbcMessageDefinition &message = messages.at(mi);
            const quint64 key = (static_cast<quint64>(message.extended ? 1 : 0) << 32)
                                | static_cast<quint64>(message.id);
            if (!m_monitorMessageIndex.contains(key))
                m_monitorMessageIndex.insert(key, mi);

            auto *messageItem = new QTreeWidgetItem(ui->dbcSignalTree);
            const QString idText =
                QString::number(message.id, 16).toUpper()
                    .rightJustified(message.extended ? 8 : 3, QLatin1Char('0'));
            const QString idDisplay =
                tr("0x%1 · %2").arg(idText, message.extended ? tr("扩展帧")
                                                             : tr("标准帧"));
            messageItem->setText(SigName, message.name);
            messageItem->setText(SigId, idDisplay);
            messageItem->setText(SigDetail,
                                 tr("%1 个信号").arg(message.signalDefinitions.size()));
            QFont nameFont = messageItem->font(SigName);
            nameFont.setBold(true);
            messageItem->setFont(SigName, nameFont);
            if (!message.definitionValid) {
                messageItem->setForeground(SigName, QColor("#c62828"));
                messageItem->setToolTip(SigName, message.invalidReason);
                messageItem->setToolTip(SigId, message.invalidReason);
                messageItem->setToolTip(SigDetail, message.invalidReason);
            }
            m_signalMessageItems.append(messageItem);

            QHash<QString, int> nameIndex;
            m_signalStates[mi].resize(message.signalDefinitions.size());
            for (int si = 0; si < message.signalDefinitions.size(); ++si) {
                const DbcSignalDefinition &definition = message.signalDefinitions.at(si);
                auto *signalItem = new QTreeWidgetItem(messageItem);
                signalItem->setText(SigName, definition.name);
                signalItem->setText(SigId, idDisplay);
                if (!definition.comment.isEmpty())
                    signalItem->setToolTip(SigName, definition.comment);
                SignalState &state = m_signalStates[mi][si];
                state.item = signalItem;
                state.unit = definition.unit;
                nameIndex.insert(definition.name, si);
            }
            m_signalNameIndex.append(nameIndex);
        }
        for (int mi = 0; mi < m_signalStates.size(); ++mi) {
            for (int si = 0; si < m_signalStates.at(mi).size(); ++si)
                updateSignalItem(mi, si);
        }
        ui->dbcSignalTree->collapseAll();
        if (m_dbcMonitorTimer && !m_dbcMonitorTimer->isActive())
            m_dbcMonitorTimer->start();
    } else if (m_dbcMonitorTimer) {
        m_dbcMonitorTimer->stop();
    }

    ui->dbcSignalTree->setUpdatesEnabled(true);
    updateSignalMonitorSummary();
}

void CanSessionWidget::updateDbcDiagnosticsToggle()
{
    if (!m_dbc)
        return;
    const int count = m_dbc->warnings().size();
    ui->dbcDiagnosticsToggleBtn->setText(
        count > 0 ? tr("文件级诊断 (%1)").arg(count) : tr("文件级诊断"));
}

void CanSessionWidget::setDbcDiagnosticsExpanded(bool expanded)
{
    ui->dbcDiagnosticsToggleBtn->blockSignals(true);
    ui->dbcDiagnosticsToggleBtn->setChecked(expanded);
    ui->dbcDiagnosticsToggleBtn->blockSignals(false);
    onDbcDiagnosticsToggled(expanded);
}

void CanSessionWidget::onDbcDiagnosticsToggled(bool checked)
{
    ui->dbcDiagnosticsEdit->setVisible(checked);
    ui->dbcDiagnosticsToggleBtn->setArrowType(checked ? Qt::DownArrow : Qt::RightArrow);
}

void CanSessionWidget::onDbcSignalSearchChanged(const QString &text)
{
    if (!m_dbc)
        return;

    const QString query = text.trimmed();
    if (query.isEmpty()) {
        for (int mi = 0; mi < m_signalMessageItems.size(); ++mi) {
            QTreeWidgetItem *messageItem = m_signalMessageItems.at(mi);
            if (!messageItem)
                continue;
            messageItem->setHidden(false);
            for (int si = 0; si < messageItem->childCount(); ++si)
                messageItem->child(si)->setHidden(false);
        }
        ui->dbcSignalTree->collapseAll();
        updateSignalMonitorSummary();
        return;
    }

    QString hexQuery = query.toLower();
    if (hexQuery.startsWith(QStringLiteral("0x")))
        hexQuery.remove(0, 2);

    const QVector<DbcMessageDefinition> &messages = m_dbc->messages();
    for (int mi = 0; mi < m_signalMessageItems.size() && mi < messages.size(); ++mi) {
        QTreeWidgetItem *messageItem = m_signalMessageItems.at(mi);
        if (!messageItem)
            continue;
        const DbcMessageDefinition &message = messages.at(mi);
        const QString idText =
            QString::number(message.id, 16).toUpper()
                .rightJustified(message.extended ? 8 : 3, QLatin1Char('0'));
        const bool messageMatches =
            message.name.contains(query, Qt::CaseInsensitive)
            || (!hexQuery.isEmpty()
                && idText.contains(hexQuery, Qt::CaseInsensitive));

        bool hasVisibleSignal = messageMatches;
        for (int si = 0; si < messageItem->childCount(); ++si) {
            QTreeWidgetItem *signalItem = messageItem->child(si);
            const bool signalMatches =
                messageMatches
                || (si < message.signalDefinitions.size()
                    && message.signalDefinitions.at(si).name.contains(
                        query, Qt::CaseInsensitive));
            signalItem->setHidden(!signalMatches);
            if (signalMatches)
                hasVisibleSignal = true;
        }
        messageItem->setHidden(!hasVisibleSignal);
        if (hasVisibleSignal)
            messageItem->setExpanded(true);
    }
    updateSignalMonitorSummary();
}

void CanSessionWidget::updateSignalMonitorForFrame(const CanMessage &msg,
                                                   const DbcDecodeResult &decoded)
{
    if (!m_dbc || decoded.signalValues.isEmpty())
        return;
    if (msg.type != CanFrameType::StandardData && msg.type != CanFrameType::ExtendedData)
        return;

    const bool extended = msg.type == CanFrameType::ExtendedData;
    const quint64 key = (static_cast<quint64>(extended ? 1 : 0) << 32)
                        | static_cast<quint64>(msg.id);
    const int messageIndex = m_monitorMessageIndex.value(key, -1);
    if (messageIndex < 0 || messageIndex >= m_signalStates.size())
        return;

    const QHash<QString, int> &nameIndex = m_signalNameIndex.at(messageIndex);
    const DbcMessageDefinition &message = m_dbc->messages().at(messageIndex);
    const QDateTime receivedAt = msg.timestamp.isValid()
        ? msg.timestamp : QDateTime::currentDateTime();
    const qint64 mono = m_monotonic.elapsed();

    for (const DbcSignalValue &value : decoded.signalValues) {
        const auto it = nameIndex.constFind(value.name);
        if (it == nameIndex.constEnd())
            continue;
        const int signalIndex = it.value();
        if (signalIndex < 0 || signalIndex >= m_signalStates.at(messageIndex).size())
            continue;

        SignalState &state = m_signalStates[messageIndex][signalIndex];
        state.received = true;
        state.stale = false;
        state.outOfRange = value.outOfRange;
        state.unknownEnum = value.unknownEnum;
        state.valueText = value.valueText.isEmpty()
            ? QString::number(value.value, 'g', 15) : value.valueText;
        state.rawValueText = value.rawValueText;
        state.enumText = value.enumText;
        state.unit = message.signalDefinitions.at(signalIndex).unit;
        state.warning = value.warning;
        state.updatedAt = receivedAt;
        state.updatedMonoMs = mono;
        markSignalDirty(messageIndex, signalIndex);
    }
}

void CanSessionWidget::updateSignalItem(int messageIndex, int signalIndex)
{
    if (!m_dbc || messageIndex < 0 || messageIndex >= m_signalStates.size())
        return;
    if (signalIndex < 0 || signalIndex >= m_signalStates.at(messageIndex).size())
        return;
    const SignalState &state = m_signalStates.at(messageIndex).at(signalIndex);
    QTreeWidgetItem *item = state.item;
    if (!item)
        return;

    const DbcSignalDefinition &definition =
        m_dbc->messages().at(messageIndex).signalDefinitions.at(signalIndex);

    QString valueText;
    QString detailText;
    QString statusText;
    if (!state.received) {
        valueText = tr("未收到");
        statusText = tr("未收到");
    } else {
        valueText = state.valueText;
        statusText = state.stale ? tr("陈旧") : tr("实时");
        if (state.outOfRange)
            statusText += tr(" · 超范围");
        if (state.unknownEnum)
            statusText += tr(" · 未定义枚举");
        detailText = tr("原始 %1").arg(state.rawValueText);
        if (!state.enumText.isEmpty())
            detailText += tr(" · %1").arg(state.enumText);
        else if (state.unknownEnum)
            detailText += tr(" · 未定义枚举");
    }

    const QString unit = state.unit.isEmpty() ? definition.unit : state.unit;
    item->setText(SigValue, valueText);
    item->setText(SigUnit, unit);
    item->setText(SigUpdated, state.received
                                  ? state.updatedAt.toString(QStringLiteral("hh:mm:ss.zzz"))
                                  : QStringLiteral("—"));
    item->setText(SigDetail, detailText);
    item->setText(SigState, statusText);

    QColor color;
    if (!state.received || state.stale)
        color = QColor("#95a5a6");
    else if (state.outOfRange)
        color = QColor("#c62828");
    else if (state.unknownEnum)
        color = QColor("#b26a00");
    else
        color = QColor("#2e7d32");
    item->setForeground(SigValue, color);
    item->setForeground(SigState, color);
    QFont valueFont = item->font(SigValue);
    valueFont.setBold(state.received && !state.stale);
    item->setFont(SigValue, valueFont);

    QString tooltip;
    if (!state.received) {
        tooltip = tr("尚未收到可解出该信号的报文");
    } else if (state.stale) {
        tooltip = tr("超过 2 秒未更新（陈旧）\n最近更新：%1")
                      .arg(state.updatedAt.toString(QStringLiteral("yyyy-MM-dd hh:mm:ss.zzz")));
    } else {
        tooltip = tr("最近更新：%1")
                      .arg(state.updatedAt.toString(QStringLiteral("yyyy-MM-dd hh:mm:ss.zzz")));
    }
    if (!state.warning.isEmpty())
        tooltip += QStringLiteral("\n") + state.warning;
    item->setToolTip(SigValue, tooltip);
    item->setToolTip(SigState, tooltip);
    item->setData(SigValue, Qt::AccessibleTextRole,
                  tr("信号 %1 当前值 %2 %3，状态 %4")
                      .arg(definition.name, valueText, unit, statusText));
}

void CanSessionWidget::markSignalDirty(int messageIndex, int signalIndex)
{
    m_dirtySignalKeys.insert(
        (static_cast<quint64>(static_cast<quint32>(messageIndex)) << 32)
        | static_cast<quint32>(signalIndex));
}

void CanSessionWidget::onDbcMonitorTick()
{
    if (!m_dbc)
        return;

    const qint64 now = m_monotonic.elapsed();
    for (int mi = 0; mi < m_signalStates.size(); ++mi) {
        QVector<SignalState> &states = m_signalStates[mi];
        for (int si = 0; si < states.size(); ++si) {
            SignalState &state = states[si];
            if (state.received && !state.stale
                && now - state.updatedMonoMs >= kDbcStaleMs) {
                state.stale = true;
                markSignalDirty(mi, si);
            }
        }
    }

    if (m_dirtySignalKeys.isEmpty())
        return;
    const QSet<quint64> dirty = m_dirtySignalKeys;
    m_dirtySignalKeys.clear();
    ui->dbcSignalTree->setUpdatesEnabled(false);
    for (quint64 key : dirty) {
        const int messageIndex = static_cast<int>(key >> 32);
        const int signalIndex = static_cast<int>(key & 0xFFFFFFFFULL);
        updateSignalItem(messageIndex, signalIndex);
    }
    ui->dbcSignalTree->setUpdatesEnabled(true);
    updateSignalMonitorSummary();
}

void CanSessionWidget::updateSignalMonitorSummary()
{
    if (!m_dbc) {
        ui->dbcSignalSummaryLabel->clear();
        return;
    }

    int total = 0;
    int received = 0;
    int visible = 0;
    for (int mi = 0; mi < m_signalStates.size(); ++mi) {
        const QVector<SignalState> &states = m_signalStates.at(mi);
        for (int si = 0; si < states.size(); ++si) {
            const SignalState &state = states.at(si);
            ++total;
            if (state.received)
                ++received;
            if (state.item && !state.item->isHidden())
                ++visible;
        }
    }

    if (!ui->dbcSignalSearchEdit->text().trimmed().isEmpty()) {
        ui->dbcSignalSummaryLabel->setText(
            tr("显示 %1 / %2 个信号，已收到 %3 个")
                .arg(visible).arg(total).arg(received));
    } else {
        ui->dbcSignalSummaryLabel->setText(
            tr("共 %1 个信号，已收到 %2 个").arg(total).arg(received));
    }
}

void CanSessionWidget::refreshDbcMonitorTexts()
{
    if (!m_dbc)
        return;

    const QVector<DbcMessageDefinition> &messages = m_dbc->messages();
    for (int mi = 0; mi < m_signalMessageItems.size() && mi < messages.size(); ++mi) {
        QTreeWidgetItem *messageItem = m_signalMessageItems.at(mi);
        if (!messageItem)
            continue;
        const DbcMessageDefinition &message = messages.at(mi);
        const QString idText =
            QString::number(message.id, 16).toUpper()
                .rightJustified(message.extended ? 8 : 3, QLatin1Char('0'));
        const QString idDisplay =
            tr("0x%1 · %2").arg(idText, message.extended ? tr("扩展帧")
                                                         : tr("标准帧"));
        messageItem->setText(SigId, idDisplay);
        messageItem->setText(SigDetail,
                             tr("%1 个信号").arg(message.signalDefinitions.size()));
        for (int si = 0; si < messageItem->childCount(); ++si)
            messageItem->child(si)->setText(SigId, idDisplay);
    }
    for (int mi = 0; mi < m_signalStates.size(); ++mi) {
        for (int si = 0; si < m_signalStates.at(mi).size(); ++si)
            updateSignalItem(mi, si);
    }
    updateSignalMonitorSummary();
    for (int row = 0; row < ui->dbcHistoryTable->rowCount() && row < m_rowRecords.size(); ++row)
        applyDbcToHistoryRow(row, m_rowRecords.at(row).decode);
}

void CanSessionWidget::updateHistoryCountLabel()
{
    const int count = ui->dbcHistoryTable ? ui->dbcHistoryTable->rowCount() : 0;
    ui->dbcHistoryCountLabel->setText(tr("%1 / %2 条").arg(count).arg(kMaxTableRows));
}

void CanSessionWidget::appendHistoryRow(int row, const CanMessage &msg,
                                        const DbcDecodeResult &decoded)
{
    if (row < 0 || row > ui->dbcHistoryTable->rowCount())
        row = ui->dbcHistoryTable->rowCount();
    ui->dbcHistoryTable->insertRow(row);

    auto makeItem = [](const QString &text, Qt::Alignment align) {
        auto *item = new QTableWidgetItem(text);
        item->setTextAlignment(align);
        item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
        return item;
    };

    const QString timeText = msg.timestamp.isValid()
        ? msg.timestamp.toString(QStringLiteral("hh:mm:ss.zzz"))
        : QStringLiteral("—");
    ui->dbcHistoryTable->setItem(row, HistTime,
                                 makeItem(timeText, Qt::AlignCenter));

    QTableWidgetItem *dirItem = makeItem(
        msg.direction == CanDirection::Rx ? QStringLiteral("Rx") : QStringLiteral("Tx"),
        Qt::AlignCenter);
    dirItem->setForeground(msg.direction == CanDirection::Rx
                               ? QColor("#2196F3") : QColor("#4CAF50"));
    ui->dbcHistoryTable->setItem(row, HistDir, dirItem);

    QTableWidgetItem *idItem = makeItem(msg.idString(), Qt::AlignCenter);
    if (msg.type == CanFrameType::ExtendedData)
        idItem->setForeground(QColor("#E91E63"));
    ui->dbcHistoryTable->setItem(row, HistId, idItem);

    ui->dbcHistoryTable->setItem(row, HistDbc,
                                 makeItem(QString(), Qt::AlignCenter));
    ui->dbcHistoryTable->setItem(row, HistName, makeItem(QString(), Qt::AlignLeft));

    ui->dbcHistoryTable->setItem(row, HistDlc,
                                 makeItem(QString::number(msg.dlc), Qt::AlignCenter));

    QTableWidgetItem *dataItem = makeItem(msg.dataHex(), Qt::AlignLeft);
    dataItem->setFont(QFont(QStringLiteral("Consolas"), 9));
    ui->dbcHistoryTable->setItem(row, HistData, dataItem);

    if (m_dbc)
        applyDbcToHistoryRow(row, decoded);
    updateHistoryCountLabel();
}

void CanSessionWidget::applyDbcToHistoryRow(int row, const DbcDecodeResult &result)
{
    if (row < 0 || row >= ui->dbcHistoryTable->rowCount())
        return;

    auto ensureItem = [this, row](int column) {
        QTableWidgetItem *item = ui->dbcHistoryTable->item(row, column);
        if (!item) {
            item = new QTableWidgetItem;
            item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
            ui->dbcHistoryTable->setItem(row, column, item);
        }
        return item;
    };

    QTableWidgetItem *statusItem = ensureItem(HistDbc);
    QTableWidgetItem *nameItem = ensureItem(HistName);
    if (!m_dbc) {
        statusItem->setText(QString());
        statusItem->setIcon(QIcon());
        statusItem->setToolTip(QString());
        statusItem->setData(Qt::UserRole, QVariant());
        statusItem->setData(Qt::AccessibleTextRole, QVariant());
        statusItem->setData(Qt::AccessibleDescriptionRole, QVariant());
        nameItem->setText(QString());
        return;
    }

    QString title;
    switch (result.status) {
    case DbcDecodeStatus::NoMatch: title = tr("无匹配的 DBC 报文定义"); break;
    case DbcDecodeStatus::Ok:      title = tr("DBC 结构解码成功"); break;
    case DbcDecodeStatus::Partial: title = tr("DBC 部分解析或存在警告"); break;
    case DbcDecodeStatus::Invalid: title = tr("DBC 结构解码失败"); break;
    }

    QString tooltip = title;
    if (!result.messageName.isEmpty())
        tooltip += tr("\n报文：%1").arg(result.messageName);
    for (const QString &warning : result.warnings)
        tooltip += QStringLiteral("\n• ") + warning;

    statusItem->setText(QString());
    statusItem->setIcon(dbcStatusIcon(result.status));
    statusItem->setTextAlignment(Qt::AlignCenter);
    statusItem->setToolTip(tooltip);
    statusItem->setData(Qt::AccessibleTextRole,
                        tr("DBC 解析状态：%1 %2").arg(title, QString()).trimmed());
    statusItem->setData(Qt::AccessibleDescriptionRole, tooltip);
    statusItem->setData(Qt::UserRole, static_cast<int>(result.status));
    nameItem->setText(result.messageName);
}

void CanSessionWidget::clearHistoryDbcColumns()
{
    for (int row = 0; row < ui->dbcHistoryTable->rowCount(); ++row) {
        if (QTableWidgetItem *item = ui->dbcHistoryTable->item(row, HistDbc)) {
            item->setText(QString());
            item->setIcon(QIcon());
            item->setToolTip(QString());
            item->setData(Qt::UserRole, QVariant());
            item->setData(Qt::AccessibleTextRole, QVariant());
            item->setData(Qt::AccessibleDescriptionRole, QVariant());
        }
        if (QTableWidgetItem *item = ui->dbcHistoryTable->item(row, HistName))
            item->setText(QString());
    }
}

void CanSessionWidget::showFrameDetail(int row)
{
    if (row < 0 || row >= m_rowRecords.size())
        return;
    const RowRecord &record = m_rowRecords.at(row);
    // 始终按当前 active DBC 重新解释这条历史帧，避免 DBC 切换后的重算批次
    // 尚未处理到该行时，信号名与位定义来自不同版本的数据库。
    const DbcDecodeResult decoded = m_dbc ? m_dbc->decode(record.message)
                                          : DbcDecodeResult();
    const DbcMessageDefinition *definition = nullptr;
    if (m_dbc
        && (record.message.type == CanFrameType::StandardData
            || record.message.type == CanFrameType::ExtendedData)) {
        definition = m_dbc->findMessage(
            record.message.id, record.message.type == CanFrameType::ExtendedData);
    }

    auto *dialog = new FrameSignalDialog(record.message, decoded,
                                         definition, this);
    connect(dialog, &FrameSignalDialog::signalActivated,
            this, &CanSessionWidget::onFrameSignalActivated);
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
}

void CanSessionWidget::onRawFrameDoubleClicked(QTableWidgetItem *item)
{
    if (item)
        showFrameDetail(item->row());
}

void CanSessionWidget::onHistoryMessageDoubleClicked(QTableWidgetItem *item)
{
    if (item)
        showFrameDetail(item->row());
}

void CanSessionWidget::onFrameSignalActivated(quint32 id, bool extended,
                                              const QString &signalName)
{
    navigateToDbcSignal(id, extended, signalName);
}

void CanSessionWidget::navigateToDbcSignal(quint32 id, bool extended,
                                           const QString &signalName)
{
    if (!m_dbc)
        return;
    const quint64 key = (static_cast<quint64>(extended ? 1 : 0) << 32)
                        | static_cast<quint64>(id);
    const int messageIndex = m_monitorMessageIndex.value(key, -1);
    if (messageIndex < 0 || messageIndex >= m_signalMessageItems.size()
        || messageIndex >= m_signalNameIndex.size())
        return;
    const int signalIndex = m_signalNameIndex.at(messageIndex).value(signalName, -1);
    if (signalIndex < 0 || signalIndex >= m_signalStates.at(messageIndex).size())
        return;
    QTreeWidgetItem *item = m_signalStates.at(messageIndex).at(signalIndex).item;
    if (!item)
        return;

    // 搜索过滤可能隐藏了目标项；跳转时清空搜索并展开目标报文。
    if (!ui->dbcSignalSearchEdit->text().isEmpty())
        ui->dbcSignalSearchEdit->clear();
    if (QTreeWidgetItem *messageItem = item->parent()) {
        messageItem->setHidden(false);
        messageItem->setExpanded(true);
    }
    item->setHidden(false);

    ui->mainTabWidget->setCurrentWidget(ui->dbcTab);
    ui->dbcSignalTree->setCurrentItem(item);
    ui->dbcSignalTree->scrollToItem(item, QAbstractItemView::PositionAtCenter);
    item->setSelected(true);

    clearDbcHighlight();
    const QColor highlight(QStringLiteral("#fff59d"));
    for (int column = 0; column < ui->dbcSignalTree->columnCount(); ++column)
        item->setData(column, Qt::BackgroundRole, highlight);
    m_dbcHighlightMessage = messageIndex;
    m_dbcHighlightSignal = signalIndex;
    if (m_dbcHighlightTimer)
        m_dbcHighlightTimer->start();
}

void CanSessionWidget::clearDbcHighlight()
{
    if (m_dbcHighlightTimer)
        m_dbcHighlightTimer->stop();
    if (m_dbc && m_dbcHighlightMessage >= 0
        && m_dbcHighlightMessage < m_signalStates.size()
        && m_dbcHighlightSignal >= 0
        && m_dbcHighlightSignal < m_signalStates.at(m_dbcHighlightMessage).size()) {
        QTreeWidgetItem *item =
            m_signalStates.at(m_dbcHighlightMessage).at(m_dbcHighlightSignal).item;
        if (item) {
            for (int column = 0; column < ui->dbcSignalTree->columnCount(); ++column)
                item->setData(column, Qt::BackgroundRole, QVariant());
        }
    }
    m_dbcHighlightMessage = -1;
    m_dbcHighlightSignal = -1;
}

void CanSessionWidget::updateDbcColumnVisibility()
{
    ui->rxTable->setColumnHidden(ColDbc, m_dbc == nullptr);
}

void CanSessionWidget::applyDbcToRow(int row, const DbcDecodeResult &result)
{
    if (row < 0 || row >= ui->rxTable->rowCount())
        return;

    QTableWidgetItem *item = ui->rxTable->item(row, ColDbc);
    if (!item) {
        item = new QTableWidgetItem;
        item->setTextAlignment(Qt::AlignCenter);
        item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
        ui->rxTable->setItem(row, ColDbc, item);
    }

    if (!m_dbc) {
        item->setText(QString());
        item->setIcon(QIcon());
        item->setToolTip(QString());
        item->setData(Qt::UserRole, QVariant());
        item->setData(Qt::AccessibleTextRole, QVariant());
        item->setData(Qt::AccessibleDescriptionRole, QVariant());
        return;
    }

    QString title;
    switch (result.status) {
    case DbcDecodeStatus::NoMatch: title = tr("无匹配的 DBC 报文定义"); break;
    case DbcDecodeStatus::Ok:      title = tr("DBC 结构解码成功"); break;
    case DbcDecodeStatus::Partial: title = tr("DBC 部分解析或存在警告"); break;
    case DbcDecodeStatus::Invalid: title = tr("DBC 结构解码失败"); break;
    }

    QString tooltip = title;
    if (!result.messageName.isEmpty())
        tooltip += tr("\n报文：%1").arg(result.messageName);
    for (const QString &warning : result.warnings)
        tooltip += QStringLiteral("\n• ") + warning;

    item->setText(QString());
    item->setIcon(dbcStatusIcon(result.status));
    item->setTextAlignment(Qt::AlignCenter);
    item->setToolTip(tooltip);
    item->setData(Qt::AccessibleTextRole,
                  tr("DBC 解析状态：%1 %2").arg(title, QString()).trimmed());
    item->setData(Qt::AccessibleDescriptionRole, tooltip);
    item->setData(Qt::UserRole, static_cast<int>(result.status));
}

void CanSessionWidget::restartDbcRecompute()
{
    if (!m_dbcRecomputeTimer)
        return;
    m_dbcRecomputeTimer->stop();
    m_dbcRecomputeRow = 0;
    if (m_dbc && !m_rowRecords.isEmpty())
        m_dbcRecomputeTimer->start(0);
}

void CanSessionWidget::onDbcRecomputeTimeout()
{
    if (!m_dbc) {
        m_dbcRecomputeRow = 0;
        return;
    }

    constexpr int kBatchSize = 128;
    const int end = qMin(m_dbcRecomputeRow + kBatchSize, m_rowRecords.size());
    for (int row = m_dbcRecomputeRow; row < end; ++row) {
        RowRecord &record = m_rowRecords[row];
        record.decode = m_dbc->decode(record.message);
        applyDbcToRow(row, record.decode);
        applyDbcToHistoryRow(row, record.decode);
    }
    m_dbcRecomputeRow = end;

    if (m_dbc && m_dbcRecomputeRow < m_rowRecords.size())
        m_dbcRecomputeTimer->start(0);
}

// ─── 接收消息 ─────────────────────────────────────────────────

void CanSessionWidget::onFilterChanged()
{
    bool pass = ui->filterPassChk->isChecked();
    m_filterEnabled = !pass;
    m_filterEntries.clear();

    if (pass) {
        ui->filterIdEdit->setEnabled(false);
        ui->filterIdEdit->setStyleSheet("");
        return;
    }

    ui->filterIdEdit->setEnabled(true);

    QString text = ui->filterIdEdit->text().trimmed();
    if (text.isEmpty()) {
        m_filterEnabled = false;
        ui->filterIdEdit->setStyleSheet("");
        return;
    }

    // 默认十六进制，逗号分隔；支持 ID 精确匹配与 ID-Mask 两种写法：
    //   123     → (id & 0xFFFFFFFF) == 0x123
    //   123-FF0 → (id & 0xFF0) == (0x123 & 0xFF0)
    const QStringList parts = text.split(',', Qt::SkipEmptyParts);
    bool parseOk = true;
    for (const QString &part : parts) {
        QString s = part.trimmed().toUpper();
        if (s.isEmpty()) continue;

        uint32_t mask = 0xFFFFFFFF;
        QString idPart = s;
        int dashIdx = s.indexOf('-');
        if (dashIdx > 0) {
            idPart = s.left(dashIdx).trimmed();
            bool okMask = false;
            mask = s.mid(dashIdx + 1).trimmed().toUInt(&okMask, 16);
            if (!okMask) { parseOk = false; continue; }
        }

        bool okId = false;
        uint32_t id = idPart.toUInt(&okId, 16);
        if (!okId) { parseOk = false; continue; }

        FilterEntry e;
        e.id = id;
        e.mask = mask;
        m_filterEntries.append(e);
    }

    if (m_filterEntries.isEmpty()) {
        m_filterEnabled = false;
        ui->filterIdEdit->setStyleSheet(parseOk ? "" : "border: 1px solid red;");
    } else if (!parseOk) {
        ui->filterIdEdit->setStyleSheet("border: 1px solid orange;");
    } else {
        ui->filterIdEdit->setStyleSheet("border: 1px solid #4CAF50;");
    }
}

bool CanSessionWidget::passFilter(const CanMessage &msg) const
{
    if (!m_filterEnabled || m_filterEntries.isEmpty())
        return true;

    for (const FilterEntry &e : m_filterEntries) {
        if ((msg.id & e.mask) == (e.id & e.mask))
            return true;
    }
    return false;
}

void CanSessionWidget::onMessageReceived(const CanMessage &msg)
{
    if (!acceptForDisplay(msg)) return;

    m_rxCount++;
    addMessageToTable(msg);
}

void CanSessionWidget::onTransmittedFrame(const CanMessage &msg)
{
    // 共享连接把成功发送广播给所有订阅视图（包括发送方）。每个视图独立
    // 应用自己的过滤/通道显示选择，但帧本身只由共享连接产生一次。
    if (!acceptForDisplay(msg)) return;

    m_txCount++;
    addMessageToTable(msg);
}

bool CanSessionWidget::acceptForDisplay(const CanMessage &msg) const
{
    if (!passFilter(msg))
        return false;

    // 未使能的通道不显示
    for (const QCheckBox *chk : m_channelChks) {
        bool ok = false;
        int ch = chk->property("canChannel").toInt(&ok);
        if (ok && ch == msg.channel && !chk->isChecked())
            return false;
    }
    return true;
}

void CanSessionWidget::addMessageToTable(const CanMessage &msg)
{
    const DbcDecodeResult decoded = m_dbc ? m_dbc->decode(msg)
                                          : DbcDecodeResult();
    int row = ui->rxTable->rowCount();

    if (row >= kMaxTableRows) {
        ui->rxTable->removeRow(0);
        if (ui->dbcHistoryTable->rowCount() > 0)
            ui->dbcHistoryTable->removeRow(0);
        if (!m_rowRecords.isEmpty()) {
            m_rowRecords.removeFirst();
            if (m_dbcRecomputeTimer && m_dbcRecomputeTimer->isActive()
                && m_dbcRecomputeRow > 0) {
                --m_dbcRecomputeRow;
            }
        }
        row--;
    }

    ui->rxTable->insertRow(row);

    auto *timeItem = new QTableWidgetItem(msg.timestamp.toString("hh:mm:ss.zzz"));
    timeItem->setTextAlignment(Qt::AlignCenter);
    ui->rxTable->setItem(row, ColTime, timeItem);

    auto *dirItem = new QTableWidgetItem(msg.direction == CanDirection::Rx ? "Rx" : "Tx");
    dirItem->setTextAlignment(Qt::AlignCenter);
    dirItem->setForeground(msg.direction == CanDirection::Rx ? QColor("#2196F3") : QColor("#4CAF50"));
    ui->rxTable->setItem(row, ColDir, dirItem);

    auto *idItem = new QTableWidgetItem(msg.idString());
    idItem->setTextAlignment(Qt::AlignCenter);
    if (msg.type == CanFrameType::ExtendedData)
        idItem->setForeground(QColor("#E91E63"));
    ui->rxTable->setItem(row, ColId, idItem);

    auto *chItem = new QTableWidgetItem(QString("CH%1").arg(msg.channel));
    chItem->setTextAlignment(Qt::AlignCenter);
    ui->rxTable->setItem(row, ColCh, chItem);

    QString typeStr = msg.typeString();
    auto *typeItem = new QTableWidgetItem(typeStr);
    typeItem->setTextAlignment(Qt::AlignCenter);
    ui->rxTable->setItem(row, ColType, typeItem);

    auto *dlcItem = new QTableWidgetItem(QString::number(msg.dlc));
    dlcItem->setTextAlignment(Qt::AlignCenter);
    ui->rxTable->setItem(row, ColDlc, dlcItem);

    auto *dataItem = new QTableWidgetItem(msg.dataHex());
    dataItem->setFont(QFont("Consolas", 9));
    if (msg.dlc > 8) {
        // CAN FD 长数据：每 8 字节换行
        QString text = msg.dataHex();
        QString wrapped;
        int byteCnt = 0;
        for (int i = 0; i < text.length(); ++i) {
            wrapped += text[i];
            if (text[i] == ' ') {
                byteCnt++;
                if (byteCnt == 8 && i + 1 < text.length()) {
                    wrapped += '\n';
                    byteCnt = 0;
                }
            }
        }
        dataItem->setText(wrapped.trimmed());
    }
    ui->rxTable->setItem(row, ColData, dataItem);

    m_rowRecords.append(RowRecord{msg, decoded});
    applyDbcToRow(row, decoded);
    appendHistoryRow(row, msg, decoded);
    if (m_dbc)
        updateSignalMonitorForFrame(msg, decoded);

    if (msg.dlc > 8) {
        int lines = (msg.dlc + 7) / 8;
        ui->rxTable->verticalHeader()->resizeSection(row, 18 * lines);
    }

    if (ui->autoScrollChk->isChecked())
        ui->rxTable->scrollToBottom();
    if (ui->autoScrollChk->isChecked())
        ui->dbcHistoryTable->scrollToBottom();

    updateStats();
}

void CanSessionWidget::updateStats()
{
    ui->rxCountLabel->setText(tr("Rx: %1  |  Tx: %2").arg(m_rxCount).arg(m_txCount));
}

void CanSessionWidget::setCanFdEnabled(bool enabled)
{
    if (m_isCanFd == enabled)
        return;
    ui->canFdChk->setChecked(enabled);
    onCanFdToggled(enabled);
}

void CanSessionWidget::setBaudRateText(const QString &text)
{
    ui->baudCombo->setCurrentText(text);
}

void CanSessionWidget::setDataBaudRate(CanDataBaudRate dataBaud)
{
    const QString text = dataBaudRateString(dataBaud);
    if (!text.isEmpty())
        ui->dataBaudCombo->setCurrentText(text);
}

CanDataBaudRate CanSessionWidget::dataBaudRate() const
{
    if (!m_isCanFd)
        return CanDataBaudRate::None;
    return dataBaudRateFromString(ui->dataBaudCombo->currentText());
}

void CanSessionWidget::onSendDlcChanged(int dlc)
{
    if (!m_sendDataEdit) return;

    if (!m_isCanFd && dlc > 8)
        dlc = 8;

    QByteArray current = m_sendDataEdit->data();
    if (current.size() != dlc) {
        current.resize(dlc); // 新增字节为 0x00
        m_sendDataEdit->setData(current);
    }
}

void CanSessionWidget::onCanFdToggled(bool checked)
{
    m_isCanFd = checked;

    ui->connBaudPrefixLabel->setText(checked ? tr("仲裁域:") : tr("波特率:"));
    ui->dataBaudLabel->setVisible(checked);
    ui->dataBaudCombo->setVisible(checked);

    ui->sendDlcSpin->blockSignals(true);
    if (checked) {
        ui->sendDlcSpin->setRange(0, 64);
        ui->sendDlcSpin->setValue(64);
    } else {
        ui->sendDlcSpin->setRange(0, 8);
        if (ui->sendDlcSpin->value() > 8)
            ui->sendDlcSpin->setValue(8);
    }
    ui->sendDlcSpin->blockSignals(false);

    onSendDlcChanged(ui->sendDlcSpin->value());
}
