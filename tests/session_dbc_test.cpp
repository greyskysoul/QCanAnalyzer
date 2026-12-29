#include "can/canconnection.h"
#include "can/caninterface.h"
#include "ui/cansessionwidget.h"
#include "ui/dbcstatusicons.h"
#include "ui/framesignaldialog.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QEvent>
#include <QFont>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPixmap>
#include <QPushButton>
#include <QSplitter>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTabWidget>
#include <QThread>
#include <QToolButton>
#include <QTreeWidget>

#include <cstdio>
#include <cstring>
#include <functional>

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

bool hasDbcStatusIcon(const QTableWidgetItem *item, DbcDecodeStatus status)
{
    return item && item->text().isEmpty() && !item->icon().isNull()
        && item->data(Qt::UserRole).toInt() == static_cast<int>(status);
}

bool dbcStatusIconHasBackground(DbcDecodeStatus status, const QColor &color)
{
    const QImage icon(dbcStatusIconResourcePath(status));
    if (icon.isNull())
        return false;
    const QColor sample = icon.pixelColor(6, 3);
    return qAbs(sample.red() - color.red()) <= 1
        && qAbs(sample.green() - color.green()) <= 1
        && qAbs(sample.blue() - color.blue()) <= 1
        && sample.alpha() >= 250;
}

bool waitFor(const std::function<bool()> &predicate, int timeoutMs = 1500)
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

QString fixturePath(const char *name)
{
    return QDir(QString::fromUtf8(DBC_FIXTURE_DIR)).filePath(QString::fromLatin1(name));
}

void saveOptionalScreenshot(QWidget *widget, QTabWidget *tabs, int tabIndex,
                            const QString &name)
{
    const QString directory = qEnvironmentVariable("DBC_TEST_SHOT_DIR");
    if (directory.isEmpty())
        return;
    QDir().mkpath(directory);
    tabs->setCurrentIndex(tabIndex);
    QCoreApplication::processEvents();
    widget->grab().save(QDir(directory).filePath(name));
}

void saveOptionalWidgetScreenshot(QWidget *widget, const QString &name)
{
    if (!widget)
        return;
    const QString directory = qEnvironmentVariable("DBC_TEST_SHOT_DIR");
    if (directory.isEmpty())
        return;
    QDir().mkpath(directory);
    QCoreApplication::processEvents();
    widget->grab().save(QDir(directory).filePath(name));
}

CanMessage makeFrame(quint32 id, quint8 dlc, quint8 firstByte = 0)
{
    CanMessage message;
    message.id = id;
    message.type = CanFrameType::StandardData;
    message.dlc = dlc;
    if (dlc > 0)
        message.data[0] = firstByte;
    return message;
}

CanMessage makeFrameWithBytes(quint32 id, const QByteArray &bytes,
                              bool extended = false)
{
    CanMessage message;
    message.id = id;
    message.type = extended ? CanFrameType::ExtendedData
                            : CanFrameType::StandardData;
    message.dlc = static_cast<quint8>(qBound(0, bytes.size(), 64));
    std::memcpy(message.data, bytes.constData(), qMin(bytes.size(), 64));
    message.timestamp = QDateTime::currentDateTime();
    return message;
}

QTreeWidgetItem *findMessageItem(QTreeWidget *tree, const QString &messageName)
{
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
        QTreeWidgetItem *item = tree->topLevelItem(i);
        if (item->text(0) == messageName)
            return item;
    }
    return nullptr;
}

QTreeWidgetItem *findSignalItem(QTreeWidget *tree, const QString &messageName,
                                const QString &signalName)
{
    QTreeWidgetItem *messageItem = findMessageItem(tree, messageName);
    if (!messageItem)
        return nullptr;
    for (int i = 0; i < messageItem->childCount(); ++i) {
        if (messageItem->child(i)->text(0) == signalName)
            return messageItem->child(i);
    }
    return nullptr;
}

QTreeWidgetItem *findSignalRow(QTreeWidget *tree, const QString &signalName)
{
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
        if (tree->topLevelItem(i)->text(0) == signalName)
            return tree->topLevelItem(i);
    }
    return nullptr;
}

void drainEvents()
{
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
}

class FakeAdapter : public CanInterface
{
public:
    explicit FakeAdapter(QObject *parent = nullptr) : CanInterface(parent) {}

    QList<CanDeviceInfo> scanDevices() override { return {}; }
    bool open(int, CanBaudRate, CanDataBaudRate) override
    {
        m_open = true;
        return true;
    }
    void close() override { m_open = false; }
    bool isOpen() const override { return m_open; }
    bool sendMessage(const CanMessage &) override { return m_open; }
    QString adapterName() const override { return QStringLiteral("FakeAdapter"); }
    bool isAlive() const override { return m_open; }
    QList<int> availableSendChannels() const override { return {0}; }
    bool setSendChannel(int) override { return true; }
    int currentSendChannel() const override { return 0; }

    void emitFrame(const CanMessage &message) { emit messageReceived(message); }

private:
    bool m_open = false;
};

struct WidgetFixture {
    WidgetFixture()
        : connection(endpoint, params, new FakeAdapter)
    {
    }

    CanEndpointKey endpoint = []() {
        CanEndpointKey key;
        key.adapterType = static_cast<int>(CanAdapterType::PCAN);
        key.channel = 0;
        key.deviceId = QStringLiteral("test-device");
        return key;
    }();
    CanConnectionParams params{CanBaudRate::BR_500K, CanDataBaudRate::None};
    CanConnection connection;
    std::unique_ptr<CanSessionWidget> widget;

    FakeAdapter *adapter() const
    {
        return static_cast<FakeAdapter *>(connection.adapter());
    }
};

void testDbcLifecycleAndRawStatus()
{
    WidgetFixture fixture;
    fixture.widget.reset(new CanSessionWidget(1));
    QString error;
    check(fixture.connection.open(&error), "fake connection opens");
    fixture.widget->bindConnection(&fixture.connection, QStringLiteral("test view"));
    fixture.widget->resize(1000, 700);
    fixture.widget->show();
    QCoreApplication::processEvents();

    auto *table = fixture.widget->findChild<QTableWidget *>(QStringLiteral("rxTable"));
    auto *pathEdit = fixture.widget->findChild<QLineEdit *>(QStringLiteral("dbcPathEdit"));
    auto *emptyLabel = fixture.widget->findChild<QLabel *>(QStringLiteral("dbcEmptyLabel"));
    auto *statusLabel = fixture.widget->findChild<QLabel *>(QStringLiteral("dbcStatusLabel"));
    auto *reloadButton = fixture.widget->findChild<QPushButton *>(QStringLiteral("dbcReloadBtn"));
    auto *unloadButton = fixture.widget->findChild<QPushButton *>(QStringLiteral("dbcUnloadBtn"));
    auto *stack = fixture.widget->findChild<QStackedWidget *>(QStringLiteral("dbcContentStack"));
    auto *tree = fixture.widget->findChild<QTreeWidget *>(QStringLiteral("dbcSignalTree"));
    auto *diagnostics = fixture.widget->findChild<QPlainTextEdit *>(QStringLiteral("dbcDiagnosticsEdit"));
    auto *tabs = fixture.widget->findChild<QTabWidget *>(QStringLiteral("mainTabWidget"));

    check(table && pathEdit && emptyLabel && statusLabel && reloadButton
              && unloadButton && stack && tree && diagnostics && tabs,
          "DBC test widgets exist");
    if (!table || !pathEdit || !emptyLabel || !statusLabel || !reloadButton
        || !unloadButton || !stack || !tree || !diagnostics || !tabs) {
        return;
    }

    check(table->columnCount() == 8, "raw table has eight columns");
    check(table->isColumnHidden(CanSessionWidget::ColDbc), "DBC column hidden without active DBC");
    check(stack->currentWidget()->objectName() == QStringLiteral("dbcEmptyPage"),
          "DBC tab shows empty overlay initially");
    check(!reloadButton->isEnabled(), "reload disabled without DBC");
    check(!fixture.widget->hasActiveDbc(), "no active DBC initially");
    check(tabs->count() == 2 && tabs->widget(1)->objectName() == QStringLiteral("dbcTab"),
          "raw and DBC tabs exist");

    // Raw traffic works without any DBC.
    fixture.adapter()->emitFrame(makeFrame(0x123, 8, 5));
    check(table->rowCount() == 1, "raw frame is shown without DBC");
    check(table->isColumnHidden(CanSessionWidget::ColDbc), "DBC column stays hidden without DBC");

    // Failed first load keeps the session usable and records retry path.
    error.clear();
    check(!fixture.widget->loadDbcFile(fixturePath("does_not_exist.dbc"), &error),
          "missing DBC fails");
    check(!error.isEmpty(), "missing DBC error is reported");
    check(!fixture.widget->hasActiveDbc(), "failed first load activates no DBC");
    check(table->rowCount() == 1, "failed DBC load preserves raw rows");
    check(table->isColumnHidden(CanSessionWidget::ColDbc),
          "DBC column stays hidden after failed first load");
    check(stack->currentWidget()->objectName() == QStringLiteral("dbcEmptyPage"),
          "failed first load keeps overlay");
    check(reloadButton->isEnabled(), "reload enabled to retry failed load");
    check(!pathEdit->text().isEmpty(), "failed file path is displayed for retry");
    check(statusLabel->text().contains(QStringLiteral("失败")), "failure status is visible");
    check(!emptyLabel->text().isEmpty(), "failure overlay has guidance");

    // Successful load enables the column, diagnostics and definition tree.
    check(fixture.widget->loadDbcFile(fixturePath("core_vectors.dbc"), &error),
          "core_vectors loads in widget");
    check(fixture.widget->hasActiveDbc(), "active DBC set after load");
    check(fixture.widget->activeDbcPath().endsWith(QStringLiteral("core_vectors.dbc")),
          "active DBC path reported");
    check(!table->isColumnHidden(CanSessionWidget::ColDbc),
          "DBC column is visible with active DBC");
    check(stack->currentWidget()->objectName() == QStringLiteral("dbcActivePage"),
          "DBC tab shows active page");
    check(tree->topLevelItemCount() == 5, "signal tree lists five message groups");
    check(diagnostics->toPlainText().contains(QStringLiteral("无文件级诊断")),
          "clean DBC reports no file diagnostics");
    check(pathEdit->text().endsWith(QStringLiteral("core_vectors.dbc")),
          "active file path is shown");
    check(statusLabel->text().contains(QStringLiteral("5 个报文")),
          "active summary reports message count");

    // Recompute existing history: 0x123 is not in core_vectors.
    check(waitFor([&]() {
              return hasDbcStatusIcon(table->item(0, CanSessionWidget::ColDbc),
                                      DbcDecodeStatus::NoMatch);
          }),
          "existing unmatched row recomputes to help icon");
    QTableWidgetItem *oldItem = table->item(0, CanSessionWidget::ColDbc);
    check(oldItem && oldItem->toolTip().contains(QStringLiteral("无匹配")),
          "DBC status has no-match tooltip");
    check(oldItem && !oldItem->data(Qt::AccessibleTextRole).toString().isEmpty(),
          "DBC status has accessible text");
    check(oldItem && !oldItem->icon().isNull()
              && dbcStatusIconHasBackground(DbcDecodeStatus::NoMatch,
                                            QColor(QStringLiteral("#7f8c8d"))),
          "no-match icon uses gray rounded background");

    // New frames decode immediately in all four states.
    fixture.adapter()->emitFrame(makeFrame(0x100, 8, 0x2A));
    fixture.adapter()->emitFrame(makeFrame(0x100, 4, 0x2A));
    fixture.adapter()->emitFrame(makeFrame(0x100, 12, 0x2A));
    check(table->rowCount() == 4, "four raw frames stored");
    QTableWidgetItem *okItem = table->item(1, CanSessionWidget::ColDbc);
    QTableWidgetItem *shortItem = table->item(2, CanSessionWidget::ColDbc);
    QTableWidgetItem *longItem = table->item(3, CanSessionWidget::ColDbc);
    check(hasDbcStatusIcon(okItem, DbcDecodeStatus::Ok), "valid frame shows check icon");
    check(hasDbcStatusIcon(shortItem, DbcDecodeStatus::Invalid), "short frame shows close icon");
    check(hasDbcStatusIcon(longItem, DbcDecodeStatus::Partial), "long frame shows warning icon");
    check(okItem && okItem->toolTip().contains(QStringLiteral("CoreStd")),
          "check tooltip names matched message");
    check(shortItem && shortItem->toolTip().contains(QStringLiteral("短于")),
          "short frame tooltip explains length failure");
    check(longItem && longItem->toolTip().contains(QStringLiteral("长于")),
          "long frame tooltip explains length warning");
    check(shortItem && shortItem->data(Qt::AccessibleDescriptionRole).toString()
                          .contains(QStringLiteral("短于")),
          "failure tooltip is exposed as accessible description");
    check(okItem && dbcStatusIconHasBackground(DbcDecodeStatus::Ok,
                                               QColor(QStringLiteral("#2e7d32"))),
          "ok icon uses green rounded background");
    check(shortItem && dbcStatusIconHasBackground(DbcDecodeStatus::Invalid,
                                                  QColor(QStringLiteral("#c62828"))),
          "invalid icon uses red rounded background");
    check(longItem && dbcStatusIconHasBackground(DbcDecodeStatus::Partial,
                                                 QColor(QStringLiteral("#b26a00"))),
          "partial icon uses amber rounded background");
    saveOptionalScreenshot(fixture.widget.get(), tabs, 0, QStringLiteral("raw-tab.png"));
    saveOptionalScreenshot(fixture.widget.get(), tabs, 1, QStringLiteral("dbc-tab.png"));
    tabs->setCurrentIndex(0);

    // Atomic switch to another DBC recomputes every existing row.
    check(fixture.widget->loadDbcFile(fixturePath("id_collision.dbc"), &error),
          "switch to id_collision succeeds");
    check(tree->topLevelItemCount() == 2, "switched DBC rebuilds signal tree");
    check(waitFor([&]() {
              return hasDbcStatusIcon(table->item(0, CanSessionWidget::ColDbc),
                                      DbcDecodeStatus::Ok);
          }),
          "existing 0x123 row recomputes to check icon after switch");
    check(waitFor([&]() {
              return hasDbcStatusIcon(table->item(1, CanSessionWidget::ColDbc),
                                      DbcDecodeStatus::NoMatch);
          }),
          "existing 0x100 row recomputes to help icon after switch");

    // Failed replacement preserves the active database and row statuses.
    const QString activeBefore = fixture.widget->activeDbcPath();
    error.clear();
    check(!fixture.widget->loadDbcFile(fixturePath("invalid_only.dbc"), &error),
          "invalid-only DBC fails as replacement");
    check(!error.isEmpty(), "failed replacement reports error");
    check(fixture.widget->activeDbcPath() == activeBefore,
          "failed replacement keeps prior active DBC");
    check(tree->topLevelItemCount() == 2, "failed replacement keeps old tree");
    check(!table->isColumnHidden(CanSessionWidget::ColDbc),
          "failed replacement keeps DBC column visible");
    check(pathEdit->text().endsWith(QStringLiteral("id_collision.dbc")),
          "failed replacement keeps old file path displayed");
    check(hasDbcStatusIcon(table->item(0, CanSessionWidget::ColDbc), DbcDecodeStatus::Ok),
          "failed replacement keeps prior row status");

    // Unload clears active DBC and hides statuses but preserves raw history.
    fixture.widget->unloadDbc();
    check(!fixture.widget->hasActiveDbc(), "unload clears active DBC");
    check(fixture.widget->activeDbcPath().isEmpty(), "unload clears active DBC path");
    check(table->isColumnHidden(CanSessionWidget::ColDbc), "unload hides DBC column");
    check(table->rowCount() == 4, "unload preserves raw rows");
    check(stack->currentWidget()->objectName() == QStringLiteral("dbcEmptyPage"),
          "unload returns to empty overlay");
    check(tree->topLevelItemCount() == 0, "unload clears signal tree");
    check(!reloadButton->isEnabled() && !unloadButton->isEnabled(),
          "unload disables reload/unload");
    check(statusLabel->text() == QStringLiteral("未加载 DBC"), "unload resets summary");

    // Batched history recomputation handles more than one 128-row batch.
    for (int i = 0; i < 300; ++i) {
        CanMessage frame = makeFrame(1280, 8, 0);
        frame.data[1] = 0;
        fixture.adapter()->emitFrame(frame);
    }
    check(table->rowCount() == 304, "history now exceeds two recompute batches");
    check(fixture.widget->loadDbcFile(fixturePath("out_of_range.dbc"), &error),
          "out_of_range load succeeds");
    check(waitFor([&]() {
              for (int row = 4; row < table->rowCount(); ++row) {
                  QTableWidgetItem *item = table->item(row, CanSessionWidget::ColDbc);
                   if (!hasDbcStatusIcon(item, DbcDecodeStatus::Ok))
                       return false;
              }
              return true;
          }, 3000),
          "batched recompute updates every existing row");
    for (int row : {0, 1, 2, 3}) {
        check(hasDbcStatusIcon(table->item(row, CanSessionWidget::ColDbc),
                               DbcDecodeStatus::NoMatch),
              "unmatched old row gets help icon under new DBC");
    }
}

void testInvalidInitialDbcAndReloadRetry()
{
    WidgetFixture fixture;
    fixture.widget.reset(new CanSessionWidget(2));
    QString error;
    check(fixture.connection.open(&error), "second fake connection opens");
    fixture.widget->bindConnection(&fixture.connection, QStringLiteral("retry view"));

    auto *table = fixture.widget->findChild<QTableWidget *>(QStringLiteral("rxTable"));
    auto *reloadButton = fixture.widget->findChild<QPushButton *>(QStringLiteral("dbcReloadBtn"));
    auto *stack = fixture.widget->findChild<QStackedWidget *>(QStringLiteral("dbcContentStack"));
    check(table && reloadButton && stack, "retry widgets exist");
    if (!table || !reloadButton || !stack)
        return;

    fixture.adapter()->emitFrame(makeFrame(0x123, 8, 1));
    check(!fixture.widget->loadDbcFile(fixturePath("invalid_only.dbc"), &error),
          "invalid DBC fails while creating raw session");
    check(table->rowCount() == 1, "raw session remains usable after invalid initial DBC");
    check(!fixture.widget->hasActiveDbc(), "invalid initial DBC stays inactive");

    error.clear();
    check(!fixture.widget->reloadDbc(&error), "reload retries stored failed path and still fails");
    check(!error.isEmpty(), "retry failure reports error");
    check(!fixture.widget->hasActiveDbc(), "retry failure activates nothing");

    // A later manual selection switches the same view to a valid file.
    check(fixture.widget->loadDbcFile(fixturePath("id_collision.dbc"), &error),
          "manual selection after failure succeeds");
    check(fixture.widget->hasActiveDbc(), "DBC becomes active after retry with another file");
    check(stack->currentWidget()->objectName() == QStringLiteral("dbcActivePage"),
          "retry success shows active page");
    check(!table->isColumnHidden(CanSessionWidget::ColDbc),
          "retry success shows DBC column");
}

void testSignalMonitorStatesAndSearch()
{
    WidgetFixture fixture;
    fixture.widget.reset(new CanSessionWidget(3));
    QString error;
    check(fixture.connection.open(&error), "monitor fake connection opens");
    fixture.widget->bindConnection(&fixture.connection, QStringLiteral("monitor view"));
    fixture.widget->resize(1100, 760);
    fixture.widget->show();
    QCoreApplication::processEvents();

    auto *table = fixture.widget->findChild<QTableWidget *>(QStringLiteral("rxTable"));
    auto *signalTree = fixture.widget->findChild<QTreeWidget *>(QStringLiteral("dbcSignalTree"));
    auto *searchEdit = fixture.widget->findChild<QLineEdit *>(QStringLiteral("dbcSignalSearchEdit"));
    auto *summaryLabel = fixture.widget->findChild<QLabel *>(QStringLiteral("dbcSignalSummaryLabel"));
    auto *historyTable = fixture.widget->findChild<QTableWidget *>(QStringLiteral("dbcHistoryTable"));
    auto *historyCount = fixture.widget->findChild<QLabel *>(QStringLiteral("dbcHistoryCountLabel"));
    auto *diagToggle = fixture.widget->findChild<QToolButton *>(QStringLiteral("dbcDiagnosticsToggleBtn"));
    auto *diagEdit = fixture.widget->findChild<QPlainTextEdit *>(QStringLiteral("dbcDiagnosticsEdit"));
    auto *tabs = fixture.widget->findChild<QTabWidget *>(QStringLiteral("mainTabWidget"));
    check(table && signalTree && searchEdit && summaryLabel && historyTable
              && historyCount && diagToggle && diagEdit && tabs,
          "signal monitor widgets exist");
    if (!table || !signalTree || !searchEdit || !summaryLabel || !historyTable
        || !historyCount || !diagToggle || !diagEdit || !tabs) {
        return;
    }

    check(signalTree->topLevelItemCount() == 0, "monitor empty before DBC load");
    check(historyTable->rowCount() == 0, "history empty initially");
    check(historyCount->text().startsWith(QStringLiteral("0")), "history count starts at zero");

    // A frame received before loading a DBC is still tracked by the history list.
    fixture.adapter()->emitFrame(
        makeFrameWithBytes(0x100, QByteArray::fromHex("2AF401BC7A12345A")));
    check(table->rowCount() == 1, "raw frame recorded before DBC load");
    check(historyTable->rowCount() == 1, "history tracks frames without active DBC");
    check(historyTable->item(0, CanSessionWidget::HistDbc)->text().isEmpty()
              && historyTable->item(0, CanSessionWidget::HistDbc)->icon().isNull(),
          "history DBC status empty without active DBC");

    check(fixture.widget->loadDbcFile(fixturePath("core_vectors.dbc"), &error),
          "core_vectors loads for monitor");
    check(signalTree->topLevelItemCount() == 5, "signal tree lists five message groups");
    check(signalTree->topLevelItem(0) && signalTree->topLevelItem(0)->childCount() == 6
              && signalTree->topLevelItem(1)->childCount() == 4
              && signalTree->topLevelItem(2)->childCount() == 9
              && signalTree->topLevelItem(3)->childCount() == 3
              && signalTree->topLevelItem(4)->childCount() == 3,
          "every defined signal is listed per message");
    bool allCollapsed = true;
    for (int i = 0; i < signalTree->topLevelItemCount(); ++i) {
        if (signalTree->topLevelItem(i)->isExpanded())
            allCollapsed = false;
    }
    check(allCollapsed, "message groups are collapsed by default");
    check(!diagToggle->isChecked() && diagEdit->isHidden(),
          "clean DBC keeps diagnostics collapsed");
    check(diagToggle->text() == QStringLiteral("文件级诊断"),
          "clean DBC diagnostics toggle text");

    QTreeWidgetItem *leU8 = findSignalItem(signalTree, QStringLiteral("CoreStd"),
                                           QStringLiteral("LeU8"));
    QTreeWidgetItem *leS16 = findSignalItem(signalTree, QStringLiteral("CoreStd"),
                                            QStringLiteral("LeS16"));
    QTreeWidgetItem *beU16 = findSignalItem(signalTree, QStringLiteral("CoreStd"),
                                            QStringLiteral("BeU16"));
    check(leU8 && leS16 && beU16, "CoreStd monitor rows exist");
    if (!leU8 || !leS16 || !beU16)
        return;
    check(leU8->text(CanSessionWidget::SigValue) == QStringLiteral("未收到"),
          "never received signal shows placeholder instead of zero");
    check(leU8->text(CanSessionWidget::SigUnit) == QStringLiteral("count"),
          "signal unit is shown");
    check(leU8->text(CanSessionWidget::SigId).contains(QStringLiteral("0x100")),
          "signal row shows its message ID");
    check(leU8->text(CanSessionWidget::SigUpdated) == QStringLiteral("—"),
          "never received signal has no update time");
    check(leU8->text(CanSessionWidget::SigState) == QStringLiteral("未收到"),
          "never received signal marked as such");
    check(!leU8->isHidden(), "defined signals are not filtered by default");
    check(summaryLabel->text().contains(QStringLiteral("25")),
          "monitor summary lists all defined signals");

    // History recomputation after loading a DBC must not fabricate live values.
    check(waitFor([&]() {
              return hasDbcStatusIcon(historyTable->item(0, CanSessionWidget::HistDbc),
                                      DbcDecodeStatus::Ok);
          }),
          "history row recomputed after DBC load");
    check(historyTable->item(0, CanSessionWidget::HistName)->text()
              == QStringLiteral("CoreStd"),
          "history row shows decoded message name");
    check(historyTable->item(0, CanSessionWidget::HistDlc)->text() == QStringLiteral("8"),
          "history row shows DLC");
    check(historyTable->item(0, CanSessionWidget::HistData)->text()
              == QStringLiteral("2A F4 01 BC 7A 12 34 5A"),
          "history row shows raw data");
    check(leU8->text(CanSessionWidget::SigValue) == QStringLiteral("未收到"),
          "existing history does not populate live signal values");

    // Live frames update only the affected signal rows (batched by the monitor timer).
    fixture.adapter()->emitFrame(
        makeFrameWithBytes(0x100, QByteArray::fromHex("2AF401BC7A12345A")));
    check(waitFor([&]() {
              return leU8->text(CanSessionWidget::SigValue) == QStringLiteral("42");
          }),
          "live frame updates monitored signal value");
    check(leS16->text(CanSessionWidget::SigValue) == QStringLiteral("40"),
          "scaled physical value uses signal precision");
    check(beU16->text(CanSessionWidget::SigValue) == QStringLiteral("2330"),
          "second signal scale formatted correctly");
    check(leU8->text(CanSessionWidget::SigState) == QStringLiteral("实时"),
          "fresh signal marked live");
    check(leU8->text(CanSessionWidget::SigUpdated) != QStringLiteral("—"),
          "live signal shows last update time");
    check(leU8->font(CanSessionWidget::SigValue).bold(),
          "fresh signal value is emphasized");
    check(summaryLabel->text().contains(QStringLiteral("已收到 6")),
          "summary counts received signals");

    // Search matches message ID, message name and signal name.
    searchEdit->setText(QStringLiteral("LeU"));
    check(!leU8->isHidden() && leS16->isHidden(),
          "signal name search keeps only matching signals");
    check(!leU8->parent()->isHidden() && leU8->parent()->isExpanded(),
          "matching message group is expanded during search");
    QTreeWidgetItem *coreMux = findMessageItem(signalTree, QStringLiteral("CoreMux"));
    check(coreMux && coreMux->isHidden(), "non-matching message group hidden in search");
    check(summaryLabel->text().contains(QStringLiteral("显示")),
          "search summary reports visible count");

    searchEdit->setText(QStringLiteral("CoreEnum"));
    QTreeWidgetItem *coreEnum = findMessageItem(signalTree, QStringLiteral("CoreEnum"));
    check(coreEnum && !coreEnum->isHidden(), "message name search matches message");
    check(coreEnum && !coreEnum->child(0)->isHidden(),
          "message name search keeps all its signals");
    check(findMessageItem(signalTree, QStringLiteral("CoreStd"))->isHidden(),
          "message name search hides other groups");

    searchEdit->setText(QStringLiteral("0x100"));
    check(!findMessageItem(signalTree, QStringLiteral("CoreStd"))->isHidden(),
          "ID search with 0x prefix matches message");
    searchEdit->setText(QStringLiteral("100"));
    check(!findMessageItem(signalTree, QStringLiteral("CoreStd"))->isHidden(),
          "hex ID substring search matches message");
    searchEdit->clear();
    check(!findMessageItem(signalTree, QStringLiteral("CoreStd"))->isHidden(),
          "clearing search restores all signals");
    check(!leU8->parent()->isExpanded(), "clearing search collapses message groups again");
    check(leU8->text(CanSessionWidget::SigValue) == QStringLiteral("42"),
          "search does not reset live signal values");

    // Optional screenshot with live values for visual review.
    tabs->setCurrentWidget(tabs->widget(1));
    if (QTreeWidgetItem *coreStdItem =
            findMessageItem(signalTree, QStringLiteral("CoreStd"))) {
        coreStdItem->setExpanded(true);
    }
    saveOptionalWidgetScreenshot(fixture.widget.get(),
                                 QStringLiteral("signal-monitor-live.png"));

    // Staleness: 2 s without an update marks the value stale and keeps the old value.
    const QString updatedBefore = leU8->text(CanSessionWidget::SigUpdated);
    check(waitFor([&]() {
              return leU8->text(CanSessionWidget::SigState) == QStringLiteral("陈旧");
          }, 3500),
          "signal becomes stale after two seconds");
    check(leU8->text(CanSessionWidget::SigValue) == QStringLiteral("42"),
          "stale signal keeps its last value");
    check(leU8->text(CanSessionWidget::SigUpdated) == updatedBefore,
          "stale signal keeps its last update time");
    check(leU8->toolTip(CanSessionWidget::SigValue).contains(QStringLiteral("陈旧")),
          "stale tooltip explains the state");
    fixture.adapter()->emitFrame(
        makeFrameWithBytes(0x100, QByteArray::fromHex("2AF401BC7A12345A")));
    check(waitFor([&]() {
              return leU8->text(CanSessionWidget::SigState) == QStringLiteral("实时");
          }),
          "new frame clears stale state");

    // Multiplexed frames update only the active branch.
    QTreeWidgetItem *muxA = findSignalItem(signalTree, QStringLiteral("CoreMux"),
                                           QStringLiteral("MuxA"));
    QTreeWidgetItem *muxB = findSignalItem(signalTree, QStringLiteral("CoreMux"),
                                           QStringLiteral("MuxB"));
    QTreeWidgetItem *selector = findSignalItem(signalTree, QStringLiteral("CoreMux"),
                                               QStringLiteral("Selector"));
    check(muxA && muxB && selector, "mux monitor rows exist");
    if (muxA && muxB && selector) {
        QByteArray mux0(8, '\0');
        mux0[1] = 77;
        fixture.adapter()->emitFrame(makeFrameWithBytes(1024, mux0));
        check(waitFor([&]() {
                  return muxA->text(CanSessionWidget::SigValue) == QStringLiteral("77");
              }),
              "active mux branch value updates");
        check(selector->text(CanSessionWidget::SigValue) == QStringLiteral("0"),
              "mux selector value updates");
        check(muxB->text(CanSessionWidget::SigValue) == QStringLiteral("未收到"),
              "inactive mux branch stays unreceived");

        QByteArray mux1(8, '\0');
        mux1[0] = 1;
        mux1[1] = static_cast<char>(0x34);
        mux1[2] = static_cast<char>(0x12);
        fixture.adapter()->emitFrame(makeFrameWithBytes(1024, mux1));
        check(waitFor([&]() {
                  return muxB->text(CanSessionWidget::SigValue) == QStringLiteral("4660");
              }),
              "second mux branch value updates");
        check(selector->text(CanSessionWidget::SigValue) == QStringLiteral("1"),
              "mux selector follows active branch");
    }

    // Switching DBC resets monitor state but keeps raw/history rows.
    check(fixture.widget->loadDbcFile(fixturePath("out_of_range.dbc"), &error),
          "switch to out_of_range succeeds");
    check(signalTree->topLevelItemCount() == 1, "signal tree rebuilt for new DBC");
    QTreeWidgetItem *limited = findSignalItem(signalTree, QStringLiteral("Range"),
                                              QStringLiteral("Limited"));
    QTreeWidgetItem *enumSig = findSignalItem(signalTree, QStringLiteral("Range"),
                                              QStringLiteral("EnumSig"));
    check(limited && enumSig, "range monitor rows exist");
    check(limited && limited->text(CanSessionWidget::SigValue) == QStringLiteral("未收到"),
          "switching DBC clears old signal values");
    check(historyTable->rowCount() == table->rowCount(),
          "history rows remain aligned with raw rows after DBC switch");
    if (limited && enumSig) {
        QByteArray rangeBytes(8, '\0');
        rangeBytes[0] = static_cast<char>(150);
        rangeBytes[1] = 7;
        fixture.adapter()->emitFrame(makeFrameWithBytes(1280, rangeBytes));
        check(waitFor([&]() {
                  return limited->text(CanSessionWidget::SigValue) == QStringLiteral("150");
              }),
              "out-of-range value still updates monitor");
        check(limited->text(CanSessionWidget::SigState).contains(QStringLiteral("超范围")),
              "out-of-range state is shown");
        check(limited->text(CanSessionWidget::SigState).contains(QStringLiteral("实时")),
              "out-of-range signal is still live");
        check(limited->toolTip(CanSessionWidget::SigValue).contains(QStringLiteral("超出物理范围")),
              "range warning is explained in tooltip");
        check(enumSig->text(CanSessionWidget::SigState).contains(QStringLiteral("未定义枚举")),
              "unknown enum is shown as warning");

        rangeBytes[0] = 5;
        rangeBytes[1] = 0;
        fixture.adapter()->emitFrame(makeFrameWithBytes(1280, rangeBytes));
        check(waitFor([&]() {
                  return limited->text(CanSessionWidget::SigValue) == QStringLiteral("5");
              }),
              "in-range value replaces previous value");
        check(limited->text(CanSessionWidget::SigState) == QStringLiteral("实时"),
              "in-range state clears previous warning");
        check(enumSig->text(CanSessionWidget::SigDetail).contains(QStringLiteral("Zero")),
              "known enum text is shown in monitor");
    }

    // A DBC with file warnings expands diagnostics and shows the count.
    check(fixture.widget->loadDbcFile(fixturePath("partial_syntax.dbc"), &error),
          "partial_syntax loads for diagnostics");
    const int warningCount = fixture.widget->database()
        ? fixture.widget->database()->warnings().size() : 0;
    check(warningCount > 0, "partial_syntax has file warnings");
    check(diagToggle->isChecked(), "warnings expand diagnostics automatically");
    check(!diagEdit->isHidden(), "diagnostics edit visible when expanded");
    check(diagToggle->text().contains(QString::number(warningCount)),
          "diagnostics toggle reports warning count");
    check(diagEdit->toPlainText().contains(QStringLiteral("未完整解析")),
          "diagnostics text lists file warning");
    diagToggle->click();
    drainEvents();
    check(diagEdit->isHidden(), "diagnostics can be collapsed");
    diagToggle->click();
    drainEvents();
    check(!diagEdit->isHidden(), "diagnostics can be expanded again");
}

void testFrameDetailNavigationAndHistory()
{
    WidgetFixture fixture;
    fixture.widget.reset(new CanSessionWidget(4));
    QString error;
    check(fixture.connection.open(&error), "detail fake connection opens");
    fixture.widget->bindConnection(&fixture.connection, QStringLiteral("detail view"));
    fixture.widget->resize(1100, 760);
    fixture.widget->show();
    QCoreApplication::processEvents();

    auto *tabs = fixture.widget->findChild<QTabWidget *>(QStringLiteral("mainTabWidget"));
    auto *table = fixture.widget->findChild<QTableWidget *>(QStringLiteral("rxTable"));
    auto *signalTree = fixture.widget->findChild<QTreeWidget *>(QStringLiteral("dbcSignalTree"));
    auto *searchEdit = fixture.widget->findChild<QLineEdit *>(QStringLiteral("dbcSignalSearchEdit"));
    auto *historyTable = fixture.widget->findChild<QTableWidget *>(QStringLiteral("dbcHistoryTable"));
    check(tabs && table && signalTree && searchEdit && historyTable,
          "frame detail test widgets exist");
    if (!tabs || !table || !signalTree || !searchEdit || !historyTable)
        return;

    auto openDetail = [&](QTableWidget *source, int row) -> FrameSignalDialog * {
        if (!source || row < 0 || row >= source->rowCount())
            return nullptr;
        QTableWidgetItem *item = source->item(row, 0);
        if (!item)
            return nullptr;
        source->itemDoubleClicked(item);
        drainEvents();
        FrameSignalDialog *result = nullptr;
        const QList<FrameSignalDialog *> dialogs =
            fixture.widget->findChildren<FrameSignalDialog *>();
        for (FrameSignalDialog *candidate : dialogs) {
            if (candidate->isVisible())
                result = candidate;
        }
        return result;
    };
    auto closeDetail = [&](FrameSignalDialog *dialog) {
        if (dialog)
            dialog->close();
        drainEvents();
    };

    check(fixture.widget->loadDbcFile(fixturePath("core_vectors.dbc"), &error),
          "core_vectors loads for frame detail");
    fixture.adapter()->emitFrame(
        makeFrameWithBytes(0x100, QByteArray::fromHex("2AF401BC7A12345A")));
    fixture.adapter()->emitFrame(
        makeFrameWithBytes(0x100, QByteArray::fromHex("07F401BC7A12345A")));

    QTreeWidgetItem *monitorLeU8 = findSignalItem(signalTree, QStringLiteral("CoreStd"),
                                                  QStringLiteral("LeU8"));
    check(monitorLeU8 != nullptr, "monitor navigation target exists");
    check(waitFor([&]() {
              return monitorLeU8
                  && monitorLeU8->text(CanSessionWidget::SigValue) == QStringLiteral("7");
          }),
          "live monitor reflects the second frame");
    check(table->rowCount() == 2 && historyTable->rowCount() == 2,
          "raw table and history both contain two frames");

    // Detail opened from history uses that frame's decoded values, not live values.
    FrameSignalDialog *dialog = openDetail(historyTable, 0);
    check(dialog != nullptr, "history double-click opens frame detail");
    if (!dialog) {
        std::printf("dialog not opened\n");
        return;
    }
    auto *detailTree = dialog->findChild<QTreeWidget *>(QStringLiteral("frameSignalTree"));
    auto *detailSummary = dialog->findChild<QLabel *>(QStringLiteral("frameSummaryLabel"));
    auto *emptyLabel = dialog->findChild<QLabel *>(QStringLiteral("frameSignalEmptyLabel"));
    auto *warningLabel = dialog->findChild<QLabel *>(QStringLiteral("frameWarningLabel"));
    auto *rawToggle = dialog->findChild<QToolButton *>(QStringLiteral("frameRawInfoToggleBtn"));
    auto *rawEdit = dialog->findChild<QPlainTextEdit *>(QStringLiteral("frameRawInfoEdit"));
    check(detailTree && detailSummary && emptyLabel && warningLabel && rawToggle && rawEdit,
          "frame detail widgets exist");
    if (!detailTree || !detailSummary || !emptyLabel || !warningLabel || !rawToggle || !rawEdit) {
        closeDetail(dialog);
        return;
    }

    check(detailTree->topLevelItemCount() == 6, "detail lists six decoded signals");
    QTreeWidgetItem *detailLeU8 = findSignalRow(detailTree, QStringLiteral("LeU8"));
    QTreeWidgetItem *detailLeS16 = findSignalRow(detailTree, QStringLiteral("LeS16"));
    check(detailLeU8 && detailLeU8->text(1) == QStringLiteral("42"),
          "history detail uses the historical value, not the live value");
    check(detailLeU8 && detailLeU8->text(2) == QStringLiteral("count"),
          "detail shows signal unit");
    check(detailLeU8 && detailLeU8->text(4) == QStringLiteral("42"),
          "detail shows raw value");
    check(detailLeU8 && detailLeU8->text(5).contains(QStringLiteral("0|8")),
          "detail shows bit definition");
    check(detailLeS16 && detailLeS16->text(1) == QStringLiteral("40"),
          "detail formats scaled physical value");
    check(detailSummary->text().contains(QStringLiteral("CoreStd"))
              && detailSummary->text().contains(QStringLiteral("dbc_status/ok.png"))
              && detailSummary->text().contains(QStringLiteral("DBC 结构解码成功")),
          "detail summary shows status icon and accessible text");
    check(emptyLabel->isHidden(), "empty explanation hidden when signals exist");
    check(warningLabel->isHidden(), "warning label hidden for clean frame");
    check(rawEdit->isHidden(), "raw frame info collapsed by default");
    rawToggle->click();
    drainEvents();
    check(!rawEdit->isHidden(), "raw frame info expands on toggle");
    check(rawEdit->toPlainText().contains(QStringLiteral("0x100"))
              && rawEdit->toPlainText().contains(QStringLiteral("DLC：8")),
          "raw info shows ID and DLC");
    check(rawEdit->toPlainText().contains(QStringLiteral("2A F4 01 BC 7A 12 34 5A")),
          "raw info shows original frame data");
    check(rawEdit->toPlainText().contains(QStringLiteral("Rx"))
              && rawEdit->toPlainText().contains(QStringLiteral("标准数据帧")),
          "raw info shows direction and frame format");
    saveOptionalWidgetScreenshot(dialog,
                                 QStringLiteral("frame-signal-detail.png"));

    // Double-click on a signal switches to the DBC tab and locates/highlights it.
    searchEdit->setText(QStringLiteral("CoreEnum"));
    drainEvents();
    check(monitorLeU8->isHidden(), "search hides the navigation target first");
    detailTree->itemDoubleClicked(detailLeU8, 0);
    drainEvents();
    check(tabs->currentWidget()
              && tabs->currentWidget()->objectName() == QStringLiteral("dbcTab"),
          "signal double-click switches to DBC tab");
    check(searchEdit->text().isEmpty(), "navigation clears the signal search");
    check(signalTree->currentItem() == monitorLeU8,
          "target signal becomes the current item");
    check(monitorLeU8 && monitorLeU8->isSelected(), "target signal is selected");
    check(monitorLeU8 && monitorLeU8->parent()->isExpanded(),
          "target message group is expanded");
    check(monitorLeU8 && monitorLeU8->data(0, Qt::BackgroundRole).isValid(),
          "target signal is highlighted");
    check(fixture.widget->findChildren<FrameSignalDialog *>().isEmpty(),
          "detail dialog closes after navigation");
    check(waitFor([&]() {
              return monitorLeU8
                  && !monitorLeU8->data(0, Qt::BackgroundRole).isValid();
          }, 2600),
          "signal highlight clears after a short time");

    // Raw-table double-click opens detail for the clicked row.
    dialog = openDetail(table, 1);
    check(dialog != nullptr, "raw double-click opens frame detail");
    if (dialog) {
        detailTree = dialog->findChild<QTreeWidget *>(QStringLiteral("frameSignalTree"));
        QTreeWidgetItem *row = detailTree
            ? findSignalRow(detailTree, QStringLiteral("LeU8")) : nullptr;
        check(row && row->text(1) == QStringLiteral("7"),
              "raw detail decodes the clicked frame");
        saveOptionalWidgetScreenshot(dialog,
                                     QStringLiteral("frame-signal-detail-raw.png"));
        closeDetail(dialog);
        check(fixture.widget->findChildren<FrameSignalDialog *>().isEmpty(),
              "closed detail dialog is deleted");
    }

    // No-match, invalid and partial frames.
    fixture.adapter()->emitFrame(makeFrameWithBytes(0x123, QByteArray(8, '\0')));
    fixture.adapter()->emitFrame(makeFrameWithBytes(0x100, QByteArray(4, '\0')));
    fixture.adapter()->emitFrame(makeFrameWithBytes(0x100, QByteArray(12, '\0')));
    check(table->rowCount() == 5 && historyTable->rowCount() == 5,
          "raw and history keep five frames");

    dialog = openDetail(table, 2);
    check(dialog != nullptr, "no-match frame opens detail");
    if (dialog) {
        detailTree = dialog->findChild<QTreeWidget *>(QStringLiteral("frameSignalTree"));
        emptyLabel = dialog->findChild<QLabel *>(QStringLiteral("frameSignalEmptyLabel"));
        detailSummary = dialog->findChild<QLabel *>(QStringLiteral("frameSummaryLabel"));
        check(detailTree && detailTree->topLevelItemCount() == 0,
              "no-match frame lists no signals");
        check(emptyLabel && !emptyLabel->isHidden(),
              "no-match frame shows empty explanation");
        check(detailSummary && detailSummary->text().contains(QStringLiteral("无匹配")),
              "no-match frame summary shows its status");
        closeDetail(dialog);
    }

    dialog = openDetail(table, 3);
    if (dialog) {
        detailTree = dialog->findChild<QTreeWidget *>(QStringLiteral("frameSignalTree"));
        warningLabel = dialog->findChild<QLabel *>(QStringLiteral("frameWarningLabel"));
        check(detailTree && detailTree->topLevelItemCount() == 0,
              "invalid frame lists no signals");
        check(warningLabel && !warningLabel->isHidden()
                  && warningLabel->text().contains(QStringLiteral("短于")),
              "invalid frame explains the short payload");
        closeDetail(dialog);
    }

    dialog = openDetail(table, 4);
    if (dialog) {
        detailTree = dialog->findChild<QTreeWidget *>(QStringLiteral("frameSignalTree"));
        warningLabel = dialog->findChild<QLabel *>(QStringLiteral("frameWarningLabel"));
        check(detailTree && detailTree->topLevelItemCount() == 6,
              "partial frame lists its successfully decoded signals");
        check(warningLabel && !warningLabel->isHidden()
                  && warningLabel->text().contains(QStringLiteral("长于")),
              "partial frame explains the length warning");
        closeDetail(dialog);
    }
    check(hasDbcStatusIcon(historyTable->item(4, CanSessionWidget::HistDbc),
                           DbcDecodeStatus::Partial),
          "history row shows the partial warning icon");
    dialog = openDetail(historyTable, 4);
    if (dialog) {
        detailTree = dialog->findChild<QTreeWidget *>(QStringLiteral("frameSignalTree"));
        check(detailTree && detailTree->topLevelItemCount() == 6,
              "history detail for a partial frame lists decoded signals");
        closeDetail(dialog);
    }

    // Enum and unit details.
    QByteArray enumBytes(8, '\0');
    enumBytes[0] = 2;
    enumBytes[1] = 2;
    enumBytes[2] = 100;
    fixture.adapter()->emitFrame(makeFrameWithBytes(0x300, enumBytes));
    dialog = openDetail(table, 5);
    if (dialog) {
        detailTree = dialog->findChild<QTreeWidget *>(QStringLiteral("frameSignalTree"));
        QTreeWidgetItem *stateRow = detailTree
            ? findSignalRow(detailTree, QStringLiteral("State")) : nullptr;
        QTreeWidgetItem *scaledRow = detailTree
            ? findSignalRow(detailTree, QStringLiteral("ScaledState")) : nullptr;
        QTreeWidgetItem *tempRow = detailTree
            ? findSignalRow(detailTree, QStringLiteral("Temp")) : nullptr;
        check(stateRow && stateRow->text(3) == QStringLiteral("Fault"),
              "detail shows enum text");
        check(scaledRow && scaledRow->text(1) == QStringLiteral("1")
                  && scaledRow->text(3) == QStringLiteral("Two"),
              "detail shows scaled enum value and text");
        check(tempRow && tempRow->text(1) == QStringLiteral("60")
                  && tempRow->text(2) == QStringLiteral("C"),
              "detail shows offset-scaled value and unit");
        closeDetail(dialog);
    }

    QTreeWidgetItem *stateMonitor = findSignalItem(signalTree, QStringLiteral("CoreEnum"),
                                                   QStringLiteral("State"));
    check(waitFor([&]() {
              return stateMonitor
                  && stateMonitor->text(CanSessionWidget::SigDetail)
                         .contains(QStringLiteral("Fault"));
          }),
          "monitor shows enum text in its detail column");
}

void testViewConfigExportApply()
{
    WidgetFixture fixture;
    fixture.widget.reset(new CanSessionWidget(5));
    QString error;
    check(fixture.connection.open(&error), "config fake connection opens");
    fixture.widget->bindConnection(&fixture.connection, QStringLiteral("config view"));
    fixture.widget->resize(1000, 700);
    fixture.widget->show();
    QCoreApplication::processEvents();
    check(fixture.widget->loadDbcFile(fixturePath("core_vectors.dbc"), &error),
          "core_vectors loads for view config");

    auto *filterPass = fixture.widget->findChild<QCheckBox *>(QStringLiteral("filterPassChk"));
    auto *filterEdit = fixture.widget->findChild<QLineEdit *>(QStringLiteral("filterIdEdit"));
    auto *autoScroll = fixture.widget->findChild<QCheckBox *>(QStringLiteral("autoScrollChk"));
    auto *splitter = fixture.widget->findChild<QSplitter *>(QStringLiteral("dbcSplitter"));
    auto *table = fixture.widget->findChild<QTableWidget *>(QStringLiteral("rxTable"));
    auto *history = fixture.widget->findChild<QTableWidget *>(QStringLiteral("dbcHistoryTable"));
    check(filterPass && filterEdit && autoScroll && splitter && table && history,
          "view config widgets exist");
    if (!filterPass || !filterEdit || !autoScroll || !splitter || !table || !history)
        return;

    QList<QCheckBox *> channelBoxes;
    const QList<QCheckBox *> allBoxes = fixture.widget->findChildren<QCheckBox *>();
    for (QCheckBox *box : allBoxes) {
        bool ok = false;
        const int channel = box->property("canChannel").toInt(&ok);
        if (ok && channel == 0)
            channelBoxes.append(box);
    }
    check(!channelBoxes.isEmpty(), "channel enable checkbox exists");

    filterPass->setChecked(false);
    filterEdit->setText(QStringLiteral("100-7F0"));
    autoScroll->setChecked(false);
    splitter->setSizes(QList<int>{300, 180});
    for (QCheckBox *box : channelBoxes)
        box->setChecked(false);
    QCoreApplication::processEvents();

    const SessionViewConfig config = fixture.widget->viewConfig();
    check(!config.viewId.isEmpty() && config.viewId == fixture.widget->viewId(),
          "view id exported");
    check(config.endpoint == fixture.widget->endpoint(), "endpoint exported");
    check(config.params == fixture.connection.params(), "connection params exported");
    check(config.viewTitle == QStringLiteral("config view"), "view title exported");
    check(config.dbcPath == fixture.widget->activeDbcPath()
              && config.dbcPath.endsWith(QStringLiteral("core_vectors.dbc")),
          "active DBC path exported");
    check(!config.filter.passAll
              && config.filter.idText == QStringLiteral("100-7F0"),
          "filter pass flag and id text exported");
    check(config.filter.channelEnabled.value(0, true) == false,
          "channel enable state exported");
    check(!config.autoScroll, "auto scroll exported");
    check(config.dbcSplitterSizes.size() >= 2
              && config.dbcSplitterSizes.at(0) > 0
              && config.dbcSplitterSizes.at(1) > 0,
          "DBC splitter sizes exported");

    // Apply a filter config and verify it really affects incoming frames.
    SessionViewConfig applied = config;
    applied.filter.passAll = false;
    applied.filter.idText = QStringLiteral("123");
    applied.filter.channelEnabled.clear();
    applied.filter.channelEnabled.insert(0, true);
    applied.autoScroll = true;
    applied.dbcSplitterSizes = QList<int>{360, 220};
    fixture.widget->applyViewConfig(applied);
    QCoreApplication::processEvents();
    check(!filterPass->isChecked() && filterEdit->text() == QStringLiteral("123"),
          "filter config applied to widgets");
    check(autoScroll->isChecked(), "auto scroll applied");
    check(splitter->sizes().size() >= 2 && splitter->sizes().at(0) > 0,
          "splitter sizes applied");
    check(fixture.widget->activeDbcPath().endsWith(QStringLiteral("core_vectors.dbc")),
          "applying view config does not load/unload DBC");

    fixture.adapter()->emitFrame(makeFrame(0x123, 8, 1));
    fixture.adapter()->emitFrame(makeFrame(0x100, 8, 1));
    check(table->rowCount() == 1 && history->rowCount() == 1,
          "applied ID filter only accepts matching frame");

    // Channel enable map survives checkbox recreation and blocks disabled channels.
    SessionViewConfig disabledChannel = applied;
    disabledChannel.filter.passAll = true;
    disabledChannel.filter.idText.clear();
    disabledChannel.filter.channelEnabled.insert(0, false);
    fixture.widget->applyViewConfig(disabledChannel);
    QCoreApplication::processEvents();
    for (QCheckBox *box : fixture.widget->findChildren<QCheckBox *>()) {
        bool ok = false;
        const int channel = box->property("canChannel").toInt(&ok);
        if (ok && channel == 0)
            check(!box->isChecked(), "channel checkbox reflects applied disabled state");
    }
    fixture.adapter()->emitFrame(makeFrame(0x100, 8, 2));
    check(table->rowCount() == 1 && history->rowCount() == 1,
          "disabled channel frame is not displayed");

    fixture.widget->setViewId(QStringLiteral("persisted-view-id"));
    check(fixture.widget->viewId() == QStringLiteral("persisted-view-id")
              && fixture.widget->viewConfig().viewId == QStringLiteral("persisted-view-id"),
          "view id can be restored from persistence");
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    testDbcLifecycleAndRawStatus();
    testInvalidInitialDbcAndReloadRetry();
    testSignalMonitorStatesAndSearch();
    testFrameDetailNavigationAndHistory();
    testViewConfigExportApply();

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
