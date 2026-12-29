#include "sessionconfigdialog.h"
#include "ui_sessionconfigdialog.h"
#include "can/canmanager.h"
#include "can/canconnection.h"
#ifndef Q_OS_LINUX
#include "can/pcanadapter.h"
#include "can/gsusbadapter.h"
#endif
#include "can/zcanfdadapter.h"
#ifndef Q_OS_LINUX
#include "can/zcanadapter.h"
#endif
#include "can/socketcanadapter.h"
#ifdef QT_DEBUG
#include "can/mockcanadapter.h"
#endif

#include <QPushButton>
#include <QMessageBox>
#include <QEvent>
#include <QSignalBlocker>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>

SessionConfigDialog::SessionConfigDialog(CanManager *canManager, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SessionConfigDialog)
    , m_canManager(canManager)
{
    ui->setupUi(this);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    setMinimumSize(460, 380);

#ifdef Q_OS_LINUX
    ui->adapterCombo->addItem("SocketCAN", static_cast<int>(CanAdapterType::SocketCAN));
#else
    ui->adapterCombo->addItem("PCAN", static_cast<int>(CanAdapterType::PCAN));
    ui->adapterCombo->addItem("gs_usb (candleLight)", static_cast<int>(CanAdapterType::GsUsb));
#endif
    ui->adapterCombo->addItem("ZCANFD (USBCANFD)", static_cast<int>(CanAdapterType::ZCANFD));
#ifndef Q_OS_LINUX
    ui->adapterCombo->addItem("ZCAN (USBCAN)", static_cast<int>(CanAdapterType::ZCAN));
#endif
#ifdef QT_DEBUG
    ui->adapterCombo->addItem(tr("MockCAN (虚拟调试)"), static_cast<int>(CanAdapterType::MockCan));
#endif

    // 切换适配器只重置列表，不自动扫描（扫描可能阻塞）
    connect(ui->adapterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SessionConfigDialog::onAdapterChanged);
    connect(ui->deviceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SessionConfigDialog::onDeviceChanged);

    ui->refreshBtn->setStyleSheet(
        "QPushButton { background-color: #607d8b; color: white; font-weight: bold; "
        "border-radius: 3px; padding: 4px 8px; }"
        "QPushButton:hover { background-color: #455a64; }");
    connect(ui->refreshBtn, &QPushButton::clicked, this, &SessionConfigDialog::scanDevices);

    ui->baudCombo->addItems({"1M", "800K", "500K", "250K", "125K", "100K", "50K", "20K", "10K", "5K"});
    ui->baudCombo->setCurrentText("500K");

    connect(ui->canFdChk, &QCheckBox::toggled, this, &SessionConfigDialog::onCanFdToggled);
    connect(ui->dbcBrowseBtn, &QPushButton::clicked, this, [this]() {
        const QString current = ui->dbcPathEdit->text().trimmed();
        const QString startDir = current.isEmpty()
            ? QDir::homePath()
            : QFileInfo(current).absolutePath();
        const QString filePath = QFileDialog::getOpenFileName(
            this, tr("选择 DBC 文件"), startDir,
            tr("DBC 文件 (*.dbc);;所有文件 (*)"));
        if (!filePath.isEmpty())
            ui->dbcPathEdit->setText(QDir::toNativeSeparators(filePath));
    });

    // 数据域波特率项由枚举派生，避免与 dataBaudRateString() 的字符串脱节
    for (CanDataBaudRate r : selectableDataBaudRates())
        ui->dataBaudCombo->addItem(dataBaudRateString(r));
    ui->dataBaudCombo->setCurrentText(dataBaudRateString(CanDataBaudRate::BR_2M));
    ui->fdGroup->setVisible(false);

    ui->statusLabel->setStyleSheet("color: #7f8c8d; font-size: 12px;");

    ui->buttonBox->button(QDialogButtonBox::Ok)->setText(tr("创建会话"));
    ui->buttonBox->button(QDialogButtonBox::Ok)->setStyleSheet(
        "QPushButton { background-color: #3498db; color: white; font-weight: bold; "
        "border-radius: 3px; padding: 4px 10px; }"
        "QPushButton:hover { background-color: #2980b9; }"
        "QPushButton:disabled { background-color: #bdc3c7; color: #95a5a6; }");
    ui->buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    ui->buttonBox->button(QDialogButtonBox::Cancel)->setStyleSheet(
        "QPushButton { background-color: #607d8b; color: white; font-weight: bold; "
        "border-radius: 3px; padding: 4px 10px; }"
        "QPushButton:hover { background-color: #455a64; }");

    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, [this]() {
        if (ui->deviceCombo->currentData().toInt() < 0) {
            QMessageBox::warning(this, tr("提示"), tr("请选择有效的 CAN 设备"));
            return;
        }
        accept();
    });
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    onAdapterChanged();
}

SessionConfigDialog::~SessionConfigDialog()
{
    delete ui;
}

void SessionConfigDialog::onAdapterChanged()
{
    ui->deviceCombo->clear();
    ui->deviceCombo->addItem(tr("点击「刷新」扫描设备"), -1);
    m_scanStatus = tr("请点击刷新按钮扫描设备");
    ui->statusLabel->setText(tr("请点击刷新按钮扫描设备"));
    if (auto *btn = ui->buttonBox->button(QDialogButtonBox::Ok))
        btn->setEnabled(false);
}

QString SessionConfigDialog::currentDeviceName() const
{
    return ui->deviceCombo->currentText().section(" [", 0, 0).trimmed();
}

void SessionConfigDialog::onDeviceChanged(int index)
{
    Q_UNUSED(index);
    refreshConnectionUi();
}

void SessionConfigDialog::refreshConnectionUi()
{
    CanConnection *existing = nullptr;
    const int adapterType = ui->adapterCombo->currentData().toInt();
    const int channel = ui->deviceCombo->currentData().toInt();
    if (channel >= 0 && m_canManager) {
        const CanEndpointKey key = CanManager::endpointKey(adapterType, channel, currentDeviceName());
        existing = m_canManager->connection(key);
    }

    {
        QSignalBlocker blockBaud(ui->baudCombo);
        QSignalBlocker blockFd(ui->canFdChk);
        QSignalBlocker blockData(ui->dataBaudCombo);

        if (existing) {
            const CanConnectionParams params = existing->params();
            const bool isFd = params.dataBaud != CanDataBaudRate::None;
            ui->baudCombo->setCurrentText(baudRateString(params.baud));
            ui->canFdChk->setChecked(isFd);
            if (isFd)
                ui->dataBaudCombo->setCurrentText(dataBaudRateString(params.dataBaud));
            ui->baudCombo->setEnabled(false);
            ui->canFdChk->setEnabled(false);
            ui->dataBaudCombo->setEnabled(false);
            onCanFdToggled(isFd);

            const QStringList titles = m_canManager->viewTitlesForEndpoint(existing->endpoint());
            if (titles.isEmpty()) {
                ui->statusLabel->setText(
                    tr("该设备已打开，将复用现有连接（连接参数不可修改）"));
            } else {
                ui->statusLabel->setText(
                    tr("该设备已被以下视图打开，将复用现有连接：%1")
                        .arg(titles.join(tr("、"))));
            }
        } else {
            ui->baudCombo->setEnabled(true);
            ui->canFdChk->setEnabled(true);
            ui->dataBaudCombo->setEnabled(true);
            ui->statusLabel->setText(m_scanStatus.isEmpty()
                                         ? tr("请点击刷新按钮扫描设备")
                                         : m_scanStatus);
        }
    }

    if (auto *btn = ui->buttonBox->button(QDialogButtonBox::Ok))
        btn->setEnabled(ui->deviceCombo->currentData().toInt() >= 0);
}

void SessionConfigDialog::scanDevices()
{
    QString current = ui->deviceCombo->currentText();
    {
        QSignalBlocker block(ui->deviceCombo);
        ui->deviceCombo->clear();
    }

    int adapterType = ui->adapterCombo->currentData().toInt();
    QList<CanDeviceInfo> devices;

    switch (static_cast<CanAdapterType>(adapterType)) {
#ifndef Q_OS_LINUX
    case CanAdapterType::PCAN: {
        PcanAdapter adapter;
        devices = adapter.scanDevices();
        break;
    }
    case CanAdapterType::GsUsb: {
        GsUsbAdapter adapter;
        devices = adapter.scanDevices();
        break;
    }
#endif
    case CanAdapterType::ZCANFD: {
        ZcanFdAdapter adapter;
        devices = adapter.scanDevices();
        break;
    }
#ifndef Q_OS_LINUX
    case CanAdapterType::ZCAN: {
        ZcanAdapter adapter;
        devices = adapter.scanDevices();
        break;
    }
#endif
#ifdef Q_OS_LINUX
    case CanAdapterType::SocketCAN: {
        SocketCanAdapter adapter;
        devices = adapter.scanDevices();
        break;
    }
#endif
#ifdef QT_DEBUG
    case CanAdapterType::MockCan: {
        MockCanAdapter adapter;
        devices = adapter.scanDevices();
        break;
    }
#endif
    default:
        // 当前平台不提供该适配器
        break;
    }

    // ZCAN/ZCANFD 在其设备已有活动连接时会从扫描结果中剔除该设备。为了让
    // 同一 endpoint 能继续创建订阅视图，把当前由我们持有的共享连接补回列表。
    if (m_canManager) {
        const QList<CanConnection *> openConnections = m_canManager->connections();
        for (CanConnection *conn : openConnections) {
            if (!conn || conn->endpoint().adapterType != adapterType)
                continue;
            bool alreadyListed = false;
            for (const CanDeviceInfo &dev : devices) {
                if (dev.channel == conn->endpoint().channel
                    && dev.name == conn->endpoint().deviceId) {
                    alreadyListed = true;
                    break;
                }
            }
            if (alreadyListed)
                continue;

            CanDeviceInfo info;
            info.name = conn->endpoint().deviceId;
            info.channel = conn->endpoint().channel;
            info.adapterType = adapterType;
            info.description = QStringLiteral("%1 [%2]")
                .arg(info.name, tr("使用中"));
            devices.append(info);
        }
    }

    if (devices.isEmpty()) {
        {
            QSignalBlocker block(ui->deviceCombo);
            ui->deviceCombo->addItem(tr("未检测到设备"), -1);
        }

#ifdef Q_OS_LINUX
        if (adapterType == static_cast<int>(CanAdapterType::SocketCAN))
            m_scanStatus = tr("⚠ 请使用 ip link 命令配置 CAN 接口波特率\n"
                              "   例: sudo ip link set can0 type can bitrate 500000");
        else
#endif
            m_scanStatus = tr("⚠ 未检测到设备，请检查连接和驱动");
        if (adapterType == static_cast<int>(CanAdapterType::ZCAN)
            || adapterType == static_cast<int>(CanAdapterType::ZCANFD)) {
            ui->statusLabel->setToolTip(tr("如已连接ZCAN设备, 请断开所有ZCAN会话后重新扫描"));
        }
    } else {
        {
            QSignalBlocker block(ui->deviceCombo);
            for (const auto &dev : devices) {
                // PCAN 每个通道单独成条，description 里含通道状态；其余适配器 name 已足够
                ui->deviceCombo->addItem(adapterType == static_cast<int>(CanAdapterType::PCAN)
                                         ? dev.description : dev.name, dev.channel);
            }
        }
        m_scanStatus = tr("✓ 检测到 %1 个设备").arg(devices.size());
        if (adapterType == static_cast<int>(CanAdapterType::ZCAN)
            || adapterType == static_cast<int>(CanAdapterType::ZCANFD)) {
            ui->statusLabel->setToolTip(tr("已连接的ZCAN设备不会被重新扫描\n断开所有ZCAN会话后可获取最新设备列表"));
        }
    }

    int idx = ui->deviceCombo->findText(current, Qt::MatchStartsWith);
    if (idx >= 0) ui->deviceCombo->setCurrentIndex(idx);

    refreshConnectionUi();
}

void SessionConfigDialog::onCanFdToggled(bool checked)
{
    if (checked) {
        ui->baudLabel->setText(tr("仲裁域波特率:"));
        ui->fdGroup->setVisible(true);
    } else {
        ui->baudLabel->setText(tr("波特率:"));
        ui->fdGroup->setVisible(false);
    }
    adjustSize();
}

void SessionConfigDialog::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::LanguageChange) {
        ui->retranslateUi(this);
        ui->buttonBox->button(QDialogButtonBox::Ok)->setText(tr("创建会话"));
        ui->buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
        // retranslateUi 会把标签复位为 .ui 文本，需按当前 FD 状态重建
        ui->baudLabel->setText(ui->canFdChk->isChecked() ? tr("仲裁域波特率:")
                                                        : tr("波特率:"));
        onAdapterChanged();
    }
    QDialog::changeEvent(event);
}

bool SessionConfigDialog::configure(int &channel, CanBaudRate &baud, bool &isCanFd,
                                    CanDataBaudRate &dataBaud, int &adapterType, QString &deviceName,
                                    QString &viewTitle, QString &dbcPath)
{
    if (exec() != QDialog::Accepted)
        return false;

    adapterType = ui->adapterCombo->currentData().toInt();
    channel = ui->deviceCombo->currentData().toInt();
    deviceName = currentDeviceName();
    baud = baudRateFromString(ui->baudCombo->currentText());
    isCanFd = ui->canFdChk->isChecked();
    dataBaud = isCanFd ? dataBaudRateFromString(ui->dataBaudCombo->currentText())
                       : CanDataBaudRate::None;
    viewTitle = ui->titleEdit->text().trimmed();
    dbcPath = ui->dbcPathEdit->text().trimmed();

    // 选中的 endpoint 已有共享连接时，以共享连接的实际参数为准。
    if (m_canManager) {
        const CanEndpointKey key = CanManager::endpointKey(adapterType, channel, deviceName);
        if (CanConnection *existing = m_canManager->connection(key)) {
            baud = existing->params().baud;
            dataBaud = existing->params().dataBaud;
            isCanFd = dataBaud != CanDataBaudRate::None;
        }
    }

    return true;
}
