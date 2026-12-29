#ifndef CANSESSIONWIDGET_H
#define CANSESSIONWIDGET_H

#include "can/canconnection.h"
#include "can/canmessage.h"
#include "can/sessionviewconfig.h"
#include "dbc/dbcdatabase.h"
#include <QWidget>
#include <QTableWidget>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QCheckBox>
#include <QDateTime>
#include <QElapsedTimer>
#include <QGroupBox>
#include <QHash>
#include <QSet>
#include <QTimer>
#include <QLayout>
#include <QPointer>
#include <QVector>

class QHexEdit;
class QTreeWidgetItem;

QT_BEGIN_NAMESPACE
namespace Ui { class CanSessionWidget; }
QT_END_NAMESPACE

/// 单个 CAN 会话面板 —— 作为可停靠的独立窗口
class CanSessionWidget : public QWidget
{
    Q_OBJECT

public:
    /// 接收表格列索引
    enum RxTableColumn {
        ColTime = 0,
        ColDir  = 1,
        ColId   = 2,
        ColDbc  = 3,
        ColCh   = 4,     // 通道
        ColType = 5,
        ColDlc  = 6,
        ColData = 7
    };

    /// DBC 实时信号监视树列索引
    enum SignalColumn {
        SigName = 0,
        SigId = 1,
        SigValue = 2,
        SigUnit = 3,
        SigUpdated = 4,
        SigDetail = 5,
        SigState = 6
    };

    /// DBC 历史消息表列索引
    enum HistoryColumn {
        HistTime = 0,
        HistDir = 1,
        HistId = 2,
        HistDbc = 3,
        HistName = 4,
        HistDlc = 5,
        HistData = 6
    };

    explicit CanSessionWidget(int sessionId, QWidget *parent = nullptr);
    ~CanSessionWidget() override;

    int sessionId() const { return m_sessionId; }
    QString viewId() const { return m_viewId; }
    void setViewId(const QString &viewId);

    /// 绑定共享连接并订阅其帧/错误/状态信号。连接由 CanConnectionManager 拥有。
    void bindConnection(CanConnection *connection, const QString &viewTitle);
    CanConnection *connection() const { return m_connection; }
    const CanEndpointKey &endpoint() const { return m_endpoint; }
    void setViewTitle(const QString &title);
    QString viewTitle() const { return m_viewTitle; }

    bool isConnected() const;

    /// 当前视图独立持有的 active DBC。
    bool hasActiveDbc() const { return m_dbc != nullptr; }
    QString activeDbcPath() const;
    const DbcDatabase *database() const { return m_dbc.get(); }

    /// 导出/应用视图级可持久化配置（过滤器、自动滚动、DBC 分栏等）。
    /// applyViewConfig 不创建连接、不加载 DBC，也不改变 endpoint/标题。
    SessionViewConfig viewConfig() const;
    void applyViewConfig(const SessionViewConfig &config);

    /// 加载/切换 DBC。失败时返回 false，并保留此前已生效的 DBC 与 raw 行。
    bool loadDbcFile(const QString &filePath, QString *error = nullptr);
    /// 重新加载当前 DBC；无 active DBC 时重试上一次失败的文件。
    bool reloadDbc(QString *error = nullptr);
    /// 卸载 active DBC，不影响 raw 收发与已显示的历史行。
    void unloadDbc();

    void setCanFdEnabled(bool enabled);
    bool isCanFdEnabled() const { return m_isCanFd; }

    /// 同步配置页面的波特率到标签页 UI
    void setBaudRateText(const QString &text);
    void setDataBaudRate(CanDataBaudRate dataBaud);

    /// 当前 UI 上选定的数据域波特率；未启用 CAN-FD 时为 None
    CanDataBaudRate dataBaudRate() const;

protected:
    void changeEvent(QEvent *event) override;

private slots:
    void onSendClicked();
    void onSendOneFrame();
    void onSendDlcChanged(int dlc);
    void onCanFdToggled(bool checked);
    void onClearClicked();
    void onSaveClicked();
    void onFilterChanged();
    void onMessageReceived(const CanMessage &msg);
    void onTransmittedFrame(const CanMessage &msg);
    void onConnectionError(const QString &error);
    void onConnectionLost(const QString &error);
    void onConnectionOpened();
    void onConnectionClosed();
    void onSendChannelChanged(int index);
    void onDbcSelectClicked();
    void onDbcReloadClicked();
    void onDbcUnloadClicked();
    void onDbcRecomputeTimeout();
    void onDbcSignalSearchChanged(const QString &text);
    void onDbcMonitorTick();
    void onDbcDiagnosticsToggled(bool checked);
    void onRawFrameDoubleClicked(QTableWidgetItem *item);
    void onHistoryMessageDoubleClicked(QTableWidgetItem *item);
    void onFrameSignalActivated(quint32 id, bool extended, const QString &signalName);

private:
    void setupUi();
    void retranslateDynamicUi();
    void addMessageToTable(const CanMessage &msg);
    void updateStats();
    void updateChannelCheckboxes();
    void refreshSendChannelCombo();
    void updateUiState(bool connected);
    void updateSendButtonState(bool sending);
    void stopSending();
    void prepareAndStartSend();
    bool passFilter(const CanMessage &msg) const;
    bool acceptForDisplay(const CanMessage &msg) const;
    CanInterface *adapter() const;
    void updateDbcUi();
    void resetDbcMonitor();
    void refreshDbcMonitorTexts();
    void updateDbcDiagnosticsToggle();
    void setDbcDiagnosticsExpanded(bool expanded);
    void updateSignalMonitorForFrame(const CanMessage &msg, const DbcDecodeResult &decoded);
    void updateSignalItem(int messageIndex, int signalIndex);
    void updateSignalMonitorSummary();
    void markSignalDirty(int messageIndex, int signalIndex);
    void updateHistoryCountLabel();
    void appendHistoryRow(int row, const CanMessage &msg, const DbcDecodeResult &decoded);
    void applyDbcToHistoryRow(int row, const DbcDecodeResult &result);
    void clearHistoryDbcColumns();
    void showFrameDetail(int row);
    void navigateToDbcSignal(quint32 id, bool extended, const QString &signalName);
    void clearDbcHighlight();
    void restartDbcRecompute();
    void applyDbcToRow(int row, const DbcDecodeResult &result);
    void updateDbcColumnVisibility();

    struct RowRecord {
        CanMessage message;
        DbcDecodeResult decode;
    };

    Ui::CanSessionWidget *ui;

    int m_sessionId;

    // 通道接收复选框，channel 值存在 "canChannel" 动态属性中
    QList<QCheckBox*> m_channelChks;

    QTimer *m_frameTimer = nullptr;  // 帧间隔发送定时器

    int          m_frameRemaining = 0;   // 剩余待发送帧数
    bool         m_sending = false;
    bool         m_sendUiActive = false; // 发送控件是否处于禁用/“停止”状态
    CanMessage   m_pendingMsg;

    QPointer<CanConnection> m_connection;
    CanEndpointKey m_endpoint;
    CanConnectionParams m_params;
    QString m_viewTitle;
    QString m_viewId;
    QMap<int, bool> m_channelEnabled;
    int            m_currentChannel = 0;
    int            m_channelIndex = 0; // 逻辑通道号（用于显示）
    int            m_adapterType = 0;

    QHexEdit      *m_sendDataEdit = nullptr; // 替换 .ui 中的 sendDataEditHolder

    bool           m_isCanFd = false;

    int m_rxCount = 0;
    int m_txCount = 0;
    static constexpr int kMaxTableRows = 5000;

    struct FilterEntry {
        uint32_t id = 0;
        uint32_t mask = 0; // 1=必须匹配, 0=不关心
    };
    QList<FilterEntry> m_filterEntries;
    bool m_filterEnabled = false;

    std::unique_ptr<DbcDatabase> m_dbc;
    QString m_dbcAttemptPath;
    QString m_dbcLastError;
    QVector<RowRecord> m_rowRecords;
    QTimer *m_dbcRecomputeTimer = nullptr;
    int m_dbcRecomputeRow = 0;

    struct SignalState {
        bool received = false;
        bool stale = false;
        bool outOfRange = false;
        bool unknownEnum = false;
        QString valueText;
        QString rawValueText;
        QString enumText;
        QString unit;
        QString warning;
        QDateTime updatedAt;
        qint64 updatedMonoMs = 0;
        QTreeWidgetItem *item = nullptr; // 归 dbcSignalTree 所有，随树重建失效
    };

    QVector<QVector<SignalState>> m_signalStates;   // [messageIndex][signalIndex]
    QVector<QTreeWidgetItem *> m_signalMessageItems;
    QVector<QHash<QString, int>> m_signalNameIndex;
    QHash<quint64, int> m_monitorMessageIndex;
    QSet<quint64> m_dirtySignalKeys;
    QElapsedTimer m_monotonic;
    QTimer *m_dbcMonitorTimer = nullptr;
    QTimer *m_dbcHighlightTimer = nullptr;
    int m_dbcHighlightMessage = -1;
    int m_dbcHighlightSignal = -1;

    static constexpr qint64 kDbcStaleMs = 2000;
    static constexpr int kDbcMonitorIntervalMs = 100;
    static constexpr int kDbcHighlightMs = 1600;
};

#endif // CANSESSIONWIDGET_H
