#include "can/canconnection.h"
#include "can/canconnectionmanager.h"
#include "can/caninterface.h"
#include "ui/cansessionwidget.h"

#include <QApplication>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QEvent>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QSet>
#include <QSpinBox>
#include <QTableWidget>
#include <QThread>
#include <QTimer>
#include <QTreeWidget>

#include <cstdio>
#include <functional>
#include <memory>
#include <vector>

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool ok, const char *what)
{
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "FAIL: %s\n", what);
    }
}

bool waitFor(const std::function<bool()> &predicate, int timeoutMs = 5000)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(2);
    }
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    return predicate();
}

void drainEvents()
{
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
}

QString fixturePath(const char *name)
{
    return QDir(QString::fromUtf8(DBC_FIXTURE_DIR))
        .filePath(QString::fromLatin1(name));
}

QTreeWidgetItem *findSignalItem(QTreeWidget *tree, const QString &messageName,
                                const QString &signalName)
{
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
        QTreeWidgetItem *messageItem = tree->topLevelItem(i);
        if (messageItem->text(0) != messageName)
            continue;
        for (int j = 0; j < messageItem->childCount(); ++j) {
            if (messageItem->child(j)->text(0) == signalName)
                return messageItem->child(j);
        }
    }
    return nullptr;
}

class FakeAdapter : public CanInterface
{
public:
    explicit FakeAdapter(QObject *parent = nullptr) : CanInterface(parent) {}

    QList<CanDeviceInfo> scanDevices() override { return {}; }

    bool open(int, CanBaudRate, CanDataBaudRate) override
    {
        ++openCalls;
        m_open = true;
        return true;
    }

    void close() override
    {
        ++closeCalls;
        m_open = false;
    }

    bool isOpen() const override { return m_open; }

    bool sendMessage(const CanMessage &msg) override
    {
        if (!m_open)
            return false;
        ++sendCalls;
        sent.append(msg);
        return true;
    }

    QString adapterName() const override { return QStringLiteral("StressFakeAdapter"); }
    bool isAlive() const override { return m_open; }
    QList<int> availableSendChannels() const override { return {0}; }
    bool setSendChannel(int) override { return true; }
    int currentSendChannel() const override { return 0; }

    void emitFrame(const CanMessage &msg) { emit messageReceived(msg); }

    int openCalls = 0;
    int closeCalls = 0;
    int sendCalls = 0;
    QList<CanMessage> sent;

private:
    bool m_open = false;
};

struct FactoryLog {
    QList<QPointer<FakeAdapter>> created;

    CanConnectionManager::AdapterFactory factory()
    {
        return [this]() {
            auto *adapter = new FakeAdapter;
            created.append(adapter);
            return static_cast<CanInterface *>(adapter);
        };
    }
};

CanEndpointKey stressEndpoint()
{
    CanEndpointKey key;
    key.adapterType = static_cast<int>(CanAdapterType::PCAN);
    key.channel = 0;
    key.deviceId = QStringLiteral("stress-device");
    return key;
}

CanMessage makeStressFrame(int sequence, quint32 id)
{
    CanMessage message;
    message.id = id;
    message.type = CanFrameType::StandardData;
    message.dlc = 8;
    message.channel = 0;
    message.timestamp = QDateTime::fromMSecsSinceEpoch(1700000000000LL + sequence);
    // Keep all CoreStd signals within their DBC value ranges. The first byte
    // carries a changing value so live-monitor text can identify the newest frame.
    message.data[0] = static_cast<quint8>(sequence & 0xFF);
    message.data[6] = 1;
    return message;
}

void applyFilter(CanSessionWidget *view, bool passAll, const QString &idText)
{
    SessionViewConfig config = view->viewConfig();
    config.filter.passAll = passAll;
    config.filter.idText = idText;
    config.autoScroll = false;
    view->applyViewConfig(config);
}

std::unique_ptr<CanSessionWidget> acquireView(CanConnectionManager &manager,
                                               CanConnection *&connection,
                                               const CanEndpointKey &key,
                                               const CanConnectionParams &params,
                                               FactoryLog &log, int sessionId,
                                               const QString &title)
{
    auto view = std::make_unique<CanSessionWidget>(sessionId);
    QString error;
    CanConnection *acquired = manager.acquire(
        key, params, log.factory(), view.get(), &error);
    if (!acquired) {
        check(false, "view acquires shared stress connection");
        return {};
    }
    if (!connection)
        connection = acquired;
    else
        check(acquired == connection, "additional view reuses the same shared connection");
    view->bindConnection(acquired, title);
    view->resize(900, 640);
    view->show();
    return view;
}

void testHighRateMultiViewCapAndFilter()
{
    CanConnectionManager manager;
    FactoryLog log;
    const CanEndpointKey key = stressEndpoint();
    const CanConnectionParams params{CanBaudRate::BR_500K, CanDataBaudRate::None};
    CanConnection *connection = nullptr;
    std::vector<std::unique_ptr<CanSessionWidget>> views;
    for (int i = 0; i < 3; ++i) {
        views.push_back(acquireView(manager, connection, key, params, log,
                                    i + 1, QStringLiteral("stress-view-%1").arg(i + 1)));
        if (!views.back())
            return;
    }
    QCoreApplication::processEvents();

    FakeAdapter *adapter = log.created.first();
    check(adapter != nullptr && log.created.size() == 1,
          "three stress views create one adapter");
    check(adapter && adapter->openCalls == 1,
          "three stress views open the adapter once");
    check(connection && connection->subscriberCount() == 3,
          "three stress views attach three subscribers");

    applyFilter(views[0].get(), true, QString());
    applyFilter(views[1].get(), false, QStringLiteral("100"));
    applyFilter(views[2].get(), true, QString());
    check(!views[1]->viewConfig().filter.passAll
              && views[1]->viewConfig().filter.idText == QStringLiteral("100"),
          "stress view filter is configured independently");
    QString error;
    check(views[2]->loadDbcFile(fixturePath("core_vectors.dbc"), &error),
          "stress view loads core DBC");
    QCoreApplication::processEvents();

    auto *tableAll = views[0]->findChild<QTableWidget *>(QStringLiteral("rxTable"));
    auto *historyAll = views[0]->findChild<QTableWidget *>(QStringLiteral("dbcHistoryTable"));
    auto *tableFiltered = views[1]->findChild<QTableWidget *>(QStringLiteral("rxTable"));
    auto *historyFiltered = views[1]->findChild<QTableWidget *>(QStringLiteral("dbcHistoryTable"));
    auto *tableDbc = views[2]->findChild<QTableWidget *>(QStringLiteral("rxTable"));
    auto *historyDbc = views[2]->findChild<QTableWidget *>(QStringLiteral("dbcHistoryTable"));
    auto *signalTree = views[2]->findChild<QTreeWidget *>(QStringLiteral("dbcSignalTree"));
    check(tableAll && historyAll && tableFiltered && historyFiltered
              && tableDbc && historyDbc && signalTree,
          "stress view tables and signal tree exist");
    if (!tableAll || !historyAll || !tableFiltered || !historyFiltered
        || !tableDbc || !historyDbc || !signalTree) {
        return;
    }

    int heartbeat = 0;
    QTimer heartbeatTimer;
    QObject::connect(&heartbeatTimer, &QTimer::timeout,
                     [&heartbeat]() { ++heartbeat; });
    heartbeatTimer.start(10);
    QElapsedTimer totalTimer;
    totalTimer.start();
    qint64 worstBatchMs = 0;
    constexpr int kFrames = 6000;
    for (int sequence = 0; sequence < kFrames; ++sequence) {
        const quint32 id = (sequence % 4 == 0) ? 0x123 : 0x100;
        adapter->emitFrame(makeStressFrame(sequence, id));
        if ((sequence + 1) % 64 == 0 || sequence + 1 == kFrames) {
            QElapsedTimer batchTimer;
            batchTimer.start();
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            worstBatchMs = qMax(worstBatchMs, batchTimer.elapsed());
        }
    }
    heartbeatTimer.stop();
    const qint64 elapsedMs = totalTimer.elapsed();
    const double framesPerSecond = elapsedMs > 0
        ? kFrames * 1000.0 / elapsedMs : 0.0;
    std::printf("stress: %d RX frames, %lld ms, %.1f frames/s, "
                "max event batch %lld ms, %d heartbeats\n",
                kFrames, static_cast<long long>(elapsedMs), framesPerSecond,
                static_cast<long long>(worstBatchMs), heartbeat);
    std::fflush(stdout);

    check(heartbeat > 0, "event loop remains responsive during multi-view RX burst");
    check(tableAll->rowCount() == 5000 && historyAll->rowCount() == 5000,
          "pass-all view caps raw and history tables at 5000 rows");
    check(tableAll->item(0, CanSessionWidget::ColId)
              && tableAll->item(0, CanSessionWidget::ColId)->text() == QStringLiteral("0x123"),
          "oldest pass-all raw row was evicted");
    check(tableAll->item(4999, CanSessionWidget::ColId)
              && tableAll->item(4999, CanSessionWidget::ColId)->text() == QStringLiteral("0x100"),
          "newest pass-all raw row is retained");
    check(historyAll->item(0, CanSessionWidget::HistId)
              && historyAll->item(0, CanSessionWidget::HistId)->text() == QStringLiteral("0x123")
              && historyAll->item(4999, CanSessionWidget::HistId)
                     ->text() == QStringLiteral("0x100"),
          "history evicts and appends in the same order as raw rows");

    check(tableFiltered->rowCount() == 4500 && historyFiltered->rowCount() == 4500,
          "filtered view retains only matching frames");
    check(tableFiltered->item(0, CanSessionWidget::ColId)
              && tableFiltered->item(0, CanSessionWidget::ColId)->text() == QStringLiteral("0x100"),
          "filtered view accepted the first matching frame");
    check(tableDbc->rowCount() == 5000 && historyDbc->rowCount() == 5000,
          "DBC view also caps raw and history tables at 5000 rows");
    check(tableDbc->item(0, CanSessionWidget::ColDbc)
              && tableDbc->item(0, CanSessionWidget::ColDbc)
                     ->data(Qt::UserRole).toInt() == static_cast<int>(DbcDecodeStatus::NoMatch),
          "DBC view first retained frame is decoded as no-match");
    check(tableDbc->item(4999, CanSessionWidget::ColDbc)
              && tableDbc->item(4999, CanSessionWidget::ColDbc)
                     ->data(Qt::UserRole).toInt() == static_cast<int>(DbcDecodeStatus::Ok),
          "DBC view newest frame is decoded as ok");

    QTreeWidgetItem *liveSignal = findSignalItem(signalTree, QStringLiteral("CoreStd"),
                                                 QStringLiteral("LeU8"));
    check(waitFor([&]() {
              return liveSignal
                  && liveSignal->text(CanSessionWidget::SigValue) == QStringLiteral("111");
          }, 3000),
          "DBC live monitor applies the latest dirty signal update");

    // A frame rejected by one view must still reach the other subscribed views.
    adapter->emitFrame(makeStressFrame(kFrames, 0x123));
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    check(tableAll->rowCount() == 5000
              && tableAll->item(4999, CanSessionWidget::ColId)
                     && tableAll->item(4999, CanSessionWidget::ColId)->text()
                            == QStringLiteral("0x123"),
          "pass-all view receives unmatched traffic after another view filters it");
    check(tableFiltered->rowCount() == 4500
              && tableFiltered->item(4499, CanSessionWidget::ColId)
                     && tableFiltered->item(4499, CanSessionWidget::ColId)->text()
                            == QStringLiteral("0x100"),
          "filtered view stays isolated from unmatched traffic");
    check(tableDbc->rowCount() == 5000
              && tableDbc->item(4999, CanSessionWidget::ColDbc)
                     && tableDbc->item(4999, CanSessionWidget::ColDbc)
                            ->data(Qt::UserRole).toInt()
                            == static_cast<int>(DbcDecodeStatus::NoMatch),
          "DBC view decodes unmatched traffic without dropping it");

    const int closeCallsBeforeFirstRelease = adapter->closeCalls;
    check(manager.release(connection, views[0].get()),
          "stress first view detaches");
    views[0].reset();
    drainEvents();
    check(adapter->closeCalls == closeCallsBeforeFirstRelease
              && connection->isOpen() && connection->subscriberCount() == 2,
          "remaining views keep the shared adapter open after one view closes");

    adapter->emitFrame(makeStressFrame(kFrames + 1, 0x100));
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    check(tableFiltered->rowCount() == 4501
              && historyFiltered->rowCount() == 4501,
          "remaining filtered view receives frames after another view closes");
    check(tableDbc->rowCount() == 5000
              && tableDbc->item(4999, CanSessionWidget::ColId)
                     && tableDbc->item(4999, CanSessionWidget::ColId)->text()
                            == QStringLiteral("0x100"),
          "remaining DBC view keeps updating its capped history");
    liveSignal = findSignalItem(signalTree, QStringLiteral("CoreStd"),
                                QStringLiteral("LeU8"));
    check(waitFor([&]() {
              return liveSignal
                  && liveSignal->text(CanSessionWidget::SigValue) == QStringLiteral("113");
          }, 3000),
          "remaining DBC view refreshes live values after first view closes");

    check(manager.release(connection, views[1].get()),
          "stress second view detaches");
    views[1].reset();
    drainEvents();
    check(adapter->isOpen() && connection->subscriberCount() == 1,
          "last remaining view keeps the shared adapter open");

    QPointer<CanConnection> connectionGuard(connection);
    const int closeCallsBeforeLastRelease = adapter->closeCalls;
    check(manager.release(connection, views[2].get()),
          "stress last view detaches");
    check(log.created.first() && log.created.first()->closeCalls > closeCallsBeforeLastRelease,
          "releasing the last view closes the shared adapter");
    views[2].reset();
    drainEvents();
    check(manager.connectionCount() == 0, "manager removes the stress connection");
    check(connectionGuard.isNull(), "manager deletes the stress connection");
    check(log.created.first().isNull(), "adapter is deleted with the last stress view");
}

void testSharedTxSingleDisplayAndNoGuessedEcho()
{
    CanConnectionManager manager;
    FactoryLog log;
    const CanEndpointKey key = stressEndpoint();
    const CanConnectionParams params{CanBaudRate::BR_500K, CanDataBaudRate::None};
    CanConnection *connection = nullptr;
    auto viewA = acquireView(manager, connection, key, params, log, 11,
                             QStringLiteral("tx-view-a"));
    if (!viewA)
        return;
    auto viewB = acquireView(manager, connection, key, params, log, 12,
                             QStringLiteral("tx-view-b"));
    if (!viewB)
        return;
    QCoreApplication::processEvents();
    FakeAdapter *adapter = log.created.first();
    check(adapter != nullptr && log.created.size() == 1 && adapter->openCalls == 1,
          "TX views share one opened adapter");
    if (!adapter)
        return;

    applyFilter(viewA.get(), true, QString());
    applyFilter(viewB.get(), true, QString());
    auto *tableA = viewA->findChild<QTableWidget *>(QStringLiteral("rxTable"));
    auto *historyA = viewA->findChild<QTableWidget *>(QStringLiteral("dbcHistoryTable"));
    auto *tableB = viewB->findChild<QTableWidget *>(QStringLiteral("rxTable"));
    auto *historyB = viewB->findChild<QTableWidget *>(QStringLiteral("dbcHistoryTable"));
    auto *sendId = viewA->findChild<QLineEdit *>(QStringLiteral("sendIdEdit"));
    auto *sendCount = viewA->findChild<QSpinBox *>(QStringLiteral("sendFrameCountSpin"));
    auto *sendPeriod = viewA->findChild<QSpinBox *>(QStringLiteral("sendPeriodSpin"));
    auto *sendButton = viewA->findChild<QPushButton *>(QStringLiteral("sendBtn"));
    check(tableA && historyA && tableB && historyB && sendId
              && sendCount && sendPeriod && sendButton,
          "TX stress widgets exist");
    if (!tableA || !historyA || !tableB || !historyB || !sendId
        || !sendCount || !sendPeriod || !sendButton) {
        return;
    }

    int transmittedEvents = 0;
    QObject::connect(connection, &CanConnection::frameTransmitted,
                     [&transmittedEvents](const CanMessage &) {
                         ++transmittedEvents;
                     });

    sendId->setText(QStringLiteral("123"));
    sendCount->setValue(4);
    sendPeriod->setValue(0);
    sendButton->click();
    check(waitFor([&]() {
              return adapter->sendCalls == 4 && tableA->rowCount() == 4
                  && historyA->rowCount() == 4 && tableB->rowCount() == 4
                  && historyB->rowCount() == 4;
          }, 3000),
          "view-originated TX burst reaches adapter and every view");
    check(transmittedEvents == 4,
          "shared connection emits exactly one TX event per sent frame");
    check(tableA->item(3, CanSessionWidget::ColDir)
              && tableA->item(3, CanSessionWidget::ColDir)->text() == QStringLiteral("Tx")
              && tableB->item(3, CanSessionWidget::ColDir)
                     && tableB->item(3, CanSessionWidget::ColDir)->text()
                            == QStringLiteral("Tx"),
          "both views show each successful TX exactly once");
    check(historyA->item(3, CanSessionWidget::HistDir)
              && historyA->item(3, CanSessionWidget::HistDir)->text() == QStringLiteral("Tx")
              && historyB->item(3, CanSessionWidget::HistDir)
                     && historyB->item(3, CanSessionWidget::HistDir)->text()
                            == QStringLiteral("Tx"),
          "TX records also appear once in each history table");
    check(adapter->sent.size() == 4
              && adapter->sent.last().id == 0x123
              && adapter->sent.last().direction == CanDirection::Tx,
          "adapter receives the requested TX frame once");

    // No adapter provides a trustworthy local echo marker. An identical RX frame
    // immediately after TX must therefore remain visible as a real receive.
    CanMessage received = adapter->sent.last();
    received.direction = CanDirection::Rx;
    received.channel = 0;
    received.timestamp = QDateTime::currentDateTime();
    adapter->emitFrame(received);
    check(tableA->rowCount() == 5 && historyA->rowCount() == 5
              && tableB->rowCount() == 5 && historyB->rowCount() == 5,
          "identical immediate RX frame is not guessed away as TX echo");
    check(tableA->item(4, CanSessionWidget::ColDir)
              && tableA->item(4, CanSessionWidget::ColDir)->text() == QStringLiteral("Rx")
              && tableB->item(4, CanSessionWidget::ColDir)
                     && tableB->item(4, CanSessionWidget::ColDir)->text()
                            == QStringLiteral("Rx"),
          "RX frame retains RX direction in both views");
    check(transmittedEvents == 4, "RX frame does not synthesize an extra TX event");

    applyFilter(viewB.get(), false, QStringLiteral("456"));
    sendId->setText(QStringLiteral("123"));
    sendCount->setValue(1);
    sendButton->click();
    check(waitFor([&]() {
              return adapter->sendCalls == 5 && tableA->rowCount() == 6
                  && historyA->rowCount() == 6;
          }, 3000),
          "filtered TX burst still sends once through shared connection");
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    check(transmittedEvents == 5,
          "filtered TX still produces one shared event");
    check(tableA->rowCount() == 6 && historyA->rowCount() == 6
              && tableA->item(5, CanSessionWidget::ColDir)
                     && tableA->item(5, CanSessionWidget::ColDir)->text()
                            == QStringLiteral("Tx"),
          "unfiltered view displays filtered-peer TX");
    check(tableB->rowCount() == 5 && historyB->rowCount() == 5
              && tableB->item(4, CanSessionWidget::ColDir)
                     && tableB->item(4, CanSessionWidget::ColDir)->text()
                            == QStringLiteral("Rx"),
          "filtered view hides non-matching TX without affecting other views");

    check(manager.release(connection, viewA.get()),
          "release TX view A");
    viewA.reset();
    check(manager.release(connection, viewB.get()),
          "release TX view B");
    viewB.reset();
    drainEvents();
    check(manager.connectionCount() == 0, "TX stress manager releases connection");
}

void testRecomputeWhileHistoryTrims()
{
    CanConnectionManager manager;
    FactoryLog log;
    const CanEndpointKey key = stressEndpoint();
    const CanConnectionParams params{CanBaudRate::BR_500K, CanDataBaudRate::None};
    CanConnection *connection = nullptr;
    auto view = acquireView(manager, connection, key, params, log, 21,
                            QStringLiteral("recompute-view"));
    if (!view)
        return;
    QCoreApplication::processEvents();
    FakeAdapter *adapter = log.created.first();
    auto *table = view->findChild<QTableWidget *>(QStringLiteral("rxTable"));
    auto *history = view->findChild<QTableWidget *>(QStringLiteral("dbcHistoryTable"));
    check(adapter && table && history, "recompute stress widgets exist");
    if (!adapter || !table || !history)
        return;

    constexpr int kFramesBeforeLoad = 4990;
    constexpr int kFramesAfterLoad = 40;
    for (int sequence = 0; sequence < kFramesBeforeLoad; ++sequence) {
        const quint32 id = (sequence % 2 == 0) ? 0x100 : 0x123;
        adapter->emitFrame(makeStressFrame(sequence, id));
        if ((sequence + 1) % 128 == 0)
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    }
    check(table->rowCount() == kFramesBeforeLoad
              && history->rowCount() == kFramesBeforeLoad,
          "recompute stress fills table just below the cap");

    QString error;
    check(view->loadDbcFile(fixturePath("core_vectors.dbc"), &error),
          "recompute stress activates DBC");
    check(QMetaObject::invokeMethod(view.get(), "onDbcRecomputeTimeout",
                                    Qt::DirectConnection),
          "deterministic recompute advances one batch before incoming frames");
    for (int sequence = kFramesBeforeLoad;
         sequence < kFramesBeforeLoad + kFramesAfterLoad; ++sequence) {
        const quint32 id = (sequence % 2 == 0) ? 0x100 : 0x123;
        adapter->emitFrame(makeStressFrame(sequence, id));
    }
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);

    auto allStatusesMatch = [&]() {
        if (table->rowCount() != 5000 || history->rowCount() != 5000)
            return false;
        for (int row = 0; row < 5000; ++row) {
            QTableWidgetItem *rawId = table->item(row, CanSessionWidget::ColId);
            QTableWidgetItem *rawStatus = table->item(row, CanSessionWidget::ColDbc);
            QTableWidgetItem *histId = history->item(row, CanSessionWidget::HistId);
            QTableWidgetItem *histStatus = history->item(row, CanSessionWidget::HistDbc);
            if (!rawId || !rawStatus || !histId || !histStatus)
                return false;
            if (rawId->text() != histId->text())
                return false;
            const int expected = rawId->text() == QStringLiteral("0x100")
                ? static_cast<int>(DbcDecodeStatus::Ok)
                : static_cast<int>(DbcDecodeStatus::NoMatch);
            const QVariant rawRole = rawStatus->data(Qt::UserRole);
            const QVariant histRole = histStatus->data(Qt::UserRole);
            if (!rawRole.isValid() || !histRole.isValid()
                || rawRole.toInt() != expected || histRole.toInt() != expected) {
                return false;
            }
        }
        return true;
    };
    check(waitFor(allStatusesMatch, 10000),
          "recompute completes with correct raw/history statuses after trimming");

    QPointer<CanConnection> connectionGuard(connection);
    QPointer<FakeAdapter> adapterGuard(adapter);
    view.reset();
    drainEvents();
    check(connectionGuard.isNull() && adapterGuard.isNull()
              && manager.connectionCount() == 0,
          "destroying the last view without explicit release closes connection safely");
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    testHighRateMultiViewCapAndFilter();
    testSharedTxSingleDisplayAndNoGuessedEcho();
    testRecomputeWhileHistoryTrims();

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
