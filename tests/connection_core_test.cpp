#include "can/canconnection.h"
#include "can/canconnectionmanager.h"
#include "can/caninterface.h"

#include <QCoreApplication>
#include <QList>
#include <QPointer>
#include <QString>

#include <cstdio>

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

void drainDeferredDeletes()
{
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();
}

class FakeAdapter : public CanInterface
{
public:
    explicit FakeAdapter(QObject *parent = nullptr) : CanInterface(parent) {}

    QList<CanDeviceInfo> scanDevices() override { return {}; }

    bool open(int channel, CanBaudRate baud, CanDataBaudRate dataBaud) override
    {
        ++openCalls;
        openedChannel = channel;
        openedBaud = baud;
        openedDataBaud = dataBaud;
        if (!openResult)
            return false;
        m_opened = true;
        return true;
    }

    void close() override
    {
        ++closeCalls;
        m_opened = false;
    }

    bool isOpen() const override { return m_opened; }

    bool sendMessage(const CanMessage &msg) override
    {
        ++sendCalls;
        if (!sendResult)
            return false;
        sent.append(msg);
        return true;
    }

    QString adapterName() const override { return QStringLiteral("FakeAdapter"); }
    bool isAlive() const override { return m_opened && alive; }

    void emitFrame(const CanMessage &msg) { emit messageReceived(msg); }
    void emitAdapterError(const QString &error) { emit errorOccurred(error); }

    int openCalls = 0;
    int closeCalls = 0;
    int sendCalls = 0;
    int openedChannel = -1;
    CanBaudRate openedBaud = CanBaudRate::BR_500K;
    CanDataBaudRate openedDataBaud = CanDataBaudRate::None;
    bool openResult = true;
    bool sendResult = true;
    bool alive = true;
    QList<CanMessage> sent;

private:
    bool m_opened = false;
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

CanEndpointKey endpoint(int adapterType, int channel, const char *deviceId)
{
    CanEndpointKey key;
    key.adapterType = adapterType;
    key.channel = channel;
    key.deviceId = QString::fromLatin1(deviceId);
    return key;
}

void testSharedConnectionLifecycle()
{
    CanConnectionManager manager;
    FactoryLog log;
    const int adapterType = static_cast<int>(CanAdapterType::PCAN);
    const CanEndpointKey key = endpoint(adapterType, 0x41, "adapter-a");
    const CanConnectionParams params{CanBaudRate::BR_500K, CanDataBaudRate::None};

    QObject subscriber1;
    auto *subscriber2 = new QObject;
    QObject subscriber3;
    QString error;

    CanConnection *connection = manager.acquire(key, params, log.factory(), &subscriber1, &error);
    check(connection != nullptr, "first acquire succeeds");
    check(error.isEmpty(), "first acquire has no error");
    check(log.created.size() == 1, "first acquire creates one adapter");
    check(log.created.first()->openCalls == 1, "first acquire opens adapter once");
    check(log.created.first()->openedChannel == key.channel, "open receives endpoint channel");
    check(log.created.first()->openedBaud == params.baud, "open receives shared baud");
    check(log.created.first()->openedDataBaud == params.dataBaud, "open receives shared data baud");
    check(connection->subscriberCount() == 1, "first subscriber attached");
    check(manager.connectionCount() == 1, "manager holds one connection");

    int rx1 = 0;
    int rx2 = 0;
    int err1 = 0;
    int err2 = 0;
    int tx1 = 0;
    int tx2 = 0;
    QObject::connect(connection, &CanConnection::frameReceived, &subscriber1,
                     [&](const CanMessage &) { ++rx1; });
    QObject::connect(connection, &CanConnection::frameReceived, subscriber2,
                     [&](const CanMessage &) { ++rx2; });
    QObject::connect(connection, &CanConnection::errorOccurred, &subscriber1,
                     [&](const QString &) { ++err1; });
    QObject::connect(connection, &CanConnection::errorOccurred, subscriber2,
                     [&](const QString &) { ++err2; });
    QObject::connect(connection, &CanConnection::frameTransmitted, &subscriber1,
                     [&](const CanMessage &) { ++tx1; });
    QObject::connect(connection, &CanConnection::frameTransmitted, subscriber2,
                     [&](const CanMessage &) { ++tx2; });

    CanConnection *same = manager.acquire(key, params, log.factory(), subscriber2, &error);
    check(same == connection, "second subscriber reuses connection");
    check(log.created.size() == 1, "second subscriber does not create adapter");
    check(log.created.first()->openCalls == 1, "second subscriber does not reopen adapter");
    check(connection->subscriberCount() == 2, "two subscribers attached");
    check(manager.connectionCount() == 1, "manager still holds one connection");

    QString openError;
    check(connection->open(&openError), "open on open connection is idempotent");
    check(log.created.first()->openCalls == 1, "idempotent open does not call adapter open again");

    const CanConnectionParams conflicting{CanBaudRate::BR_250K, CanDataBaudRate::None};
    CanConnection *conflict = manager.acquire(key, conflicting, log.factory(), &subscriber3, &error);
    check(conflict == nullptr, "parameter conflict is rejected");
    check(!error.isEmpty(), "parameter conflict explains reason");
    check(log.created.size() == 1, "parameter conflict does not create adapter");
    check(connection->params() == params, "parameter conflict does not mutate existing params");
    check(connection->subscriberCount() == 2, "parameter conflict does not attach subscriber");

    CanMessage rx;
    rx.id = 0x123;
    rx.dlc = 2;
    rx.data[0] = 0xAA;
    rx.data[1] = 0x55;
    rx.channel = key.channel;
    log.created.first()->emitFrame(rx);
    check(rx1 == 1 && rx2 == 1, "RX frame is broadcast to both subscribers");

    log.created.first()->emitAdapterError(QStringLiteral("bus warning"));
    check(err1 == 1 && err2 == 1, "adapter error is broadcast to both subscribers");
    check(connection->lastError() == QStringLiteral("bus warning"), "adapter error is retained");

    CanMessage tx;
    tx.id = 0x321;
    tx.dlc = 1;
    tx.data[0] = 0x7F;
    check(connection->sendMessage(tx), "send with open adapter succeeds");
    check(log.created.first()->sendCalls == 1, "send reaches adapter exactly once");
    check(tx1 == 1 && tx2 == 1, "successful send emits one shared TX event");
    check(rx1 == 1 && rx2 == 1, "send does not synthesize an RX echo");

    log.created.first()->sendResult = false;
    check(!connection->sendMessage(tx), "failed adapter send is reported");
    check(tx1 == 1 && tx2 == 1, "failed send emits no TX event");
    check(err1 == 2 && err2 == 2, "failed send is broadcast as connection error");

    check(manager.release(connection, &subscriber1), "release first subscriber succeeds");
    check(connection->subscriberCount() == 1, "remaining subscriber keeps connection");
    check(log.created.first()->isOpen(), "adapter remains open after releasing first subscriber");
    check(manager.connectionCount() == 1, "connection remains registered after first release");

    QPointer<CanConnection> guard(connection);
    delete subscriber2;
    check(log.created.first()->closeCalls >= 1, "last subscriber destruction closes adapter");
    check(manager.connectionCount() == 0, "last subscriber destruction removes connection");
    drainDeferredDeletes();
    check(guard.isNull(), "last subscriber destruction deletes connection");
}

void testDistinctEndpointsAndReleaseAll()
{
    CanConnectionManager manager;
    FactoryLog log;
    const int adapterType = static_cast<int>(CanAdapterType::PCAN);
    const CanConnectionParams params{CanBaudRate::BR_250K, CanDataBaudRate::BR_2M};
    QObject subscriber;
    QString error;

    const CanEndpointKey keyA = endpoint(adapterType, 1, "device-a");
    const CanEndpointKey keyB = endpoint(adapterType, 1, "device-b");
    const CanEndpointKey keyC = endpoint(adapterType + 1, 1, "device-a");

    CanConnection *a = manager.acquire(keyA, params, log.factory(), &subscriber, &error);
    CanConnection *b = manager.acquire(keyB, params, log.factory(), &subscriber, &error);
    CanConnection *c = manager.acquire(keyC, params, log.factory(), &subscriber, &error);
    check(a && b && c, "distinct endpoints acquire connections");
    check(a != b && a != c && b != c, "device id and adapter type separate endpoints");
    check(log.created.size() == 3, "distinct endpoints create separate adapters");
    check(log.created[0]->openCalls == 1 && log.created[1]->openCalls == 1
          && log.created[2]->openCalls == 1, "each endpoint opens its adapter once");
    check(a->subscriberCount() == 1 && b->subscriberCount() == 1 && c->subscriberCount() == 1,
          "same subscriber can attach to multiple endpoints");
    check(manager.connectionCount() == 3, "manager tracks all endpoints");

    QPointer<FakeAdapter> adapterA(log.created[0]);
    QPointer<FakeAdapter> adapterB(log.created[1]);
    QPointer<FakeAdapter> adapterC(log.created[2]);
    manager.releaseAll(&subscriber);
    drainDeferredDeletes();
    check(manager.connectionCount() == 0, "releaseAll removes every connection");
    check(adapterA.isNull() && adapterB.isNull() && adapterC.isNull(),
          "releaseAll deletes every adapter");
}

void testConnectionLossAndReopen()
{
    CanConnectionManager manager;
    FactoryLog log;
    const CanEndpointKey key =
        endpoint(static_cast<int>(CanAdapterType::GsUsb), 0x0102, "usb-path");
    const CanConnectionParams params{CanBaudRate::BR_500K, CanDataBaudRate::BR_2M};
    QObject subscriber;
    QString error;

    CanConnection *connection = manager.acquire(key, params, log.factory(), &subscriber, &error);
    check(connection != nullptr, "acquire connection for loss test");
    int lost = 0;
    int closed = 0;
    QObject::connect(connection, &CanConnection::connectionLost, &subscriber,
                     [&](const QString &) { ++lost; });
    QObject::connect(connection, &CanConnection::closed, &subscriber,
                     [&]() { ++closed; });

    log.created.first()->alive = false;
    connection->checkAlive();
    check(lost == 1, "lost adapter emits connectionLost");
    check(closed == 1, "lost adapter emits closed");
    check(!connection->isOpen(), "lost connection is closed");
    check(connection->isLost(), "lost connection remembers loss state");
    check(manager.connectionCount() == 1, "loss keeps connection while subscriber exists");
    check(connection->subscriberCount() == 1, "loss keeps subscriber attached");

    connection->checkAlive();
    check(lost == 1, "repeated check does not emit duplicate loss");

    log.created.first()->alive = true;
    QObject secondSubscriber;
    CanConnection *reopened = manager.acquire(
        key, params, log.factory(), &secondSubscriber, &error);
    check(reopened == connection, "new subscriber reuses the registered lost connection");
    check(log.created.size() == 1, "reopen does not create a second adapter");
    check(log.created.first()->openCalls == 2, "new subscriber reopens lost shared adapter once");
    check(log.created.first()->isOpen(), "reopened adapter is open");
    check(!connection->isLost(), "reopen clears loss state");
    check(connection->subscriberCount() == 2, "new subscriber attached after reopen");

    QPointer<CanConnection> guard(connection);
    check(manager.release(connection, &secondSubscriber), "release reopened subscriber");
    check(connection->subscriberCount() == 1, "original subscriber keeps reopened connection");
    check(log.created.first()->isOpen(), "connection stays open with remaining subscriber");
    check(manager.release(connection, &subscriber), "release last connection after reopen");
    drainDeferredDeletes();
    check(guard.isNull(), "released connection is deleted");
    check(manager.connectionCount() == 0, "manager empty after release");
}

void testAcquireFailures()
{
    CanConnectionManager manager;
    FactoryLog log;
    QObject subscriber;
    QString error;

    const CanEndpointKey key =
        endpoint(static_cast<int>(CanAdapterType::PCAN), 0x10, "adapter-fail");
    auto failingFactory = [&log]() {
        auto *adapter = new FakeAdapter;
        adapter->openResult = false;
        log.created.append(adapter);
        return static_cast<CanInterface *>(adapter);
    };
    const CanConnectionParams params{CanBaudRate::BR_500K, CanDataBaudRate::None};
    CanConnection *failed = manager.acquire(key, params, failingFactory, &subscriber, &error);
    check(failed == nullptr, "adapter open failure returns nullptr");
    check(!error.isEmpty(), "adapter open failure reports error");
    check(manager.connectionCount() == 0, "failed connection is not registered");
    check(log.created.size() == 1 && log.created.first().isNull(),
          "failed connection deletes its adapter");

    const CanEndpointKey invalid = endpoint(-1, 0, "bad");
    check(manager.acquire(invalid, params, log.factory(), &subscriber, &error) == nullptr,
          "invalid endpoint is rejected");
    check(!error.isEmpty(), "invalid endpoint reports error");
    check(manager.acquire(key, params, log.factory(), nullptr, &error) == nullptr,
          "null subscriber is rejected");
    check(manager.acquire(key, params, CanConnectionManager::AdapterFactory(), &subscriber, &error)
              == nullptr, "empty adapter factory is rejected");
    check(log.created.size() == 1, "rejected acquires do not create adapters");
    check(manager.connectionCount() == 0, "rejected acquires leave manager empty");
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    qRegisterMetaType<CanMessage>("CanMessage");

    testSharedConnectionLifecycle();
    testDistinctEndpointsAndReleaseAll();
    testConnectionLossAndReopen();
    testAcquireFailures();

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
