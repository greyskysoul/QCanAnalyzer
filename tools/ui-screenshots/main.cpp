#include "mainwindow.h"
#include "can/canmanager.h"
#include "can/canmessage.h"
#include "ui/cansessionwidget.h"
#include "ui/sessionconfigdialog.h"
#include "ui/framesignaldialog.h"
#include "ui/sessionmanagerdialog.h"
#include "persistence/sessionmanager.h"
#include "qhexedit.h"

#include <QApplication>
#include <QAction>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFont>
#include <QIcon>
#include <QLineEdit>
#include <QMetaObject>
#include <QPushButton>
#include <QPixmap>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyleFactory>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTreeWidget>
#include <QTimer>
#include <QComboBox>
#include <QDebug>

namespace {

void pumpEvents(int milliseconds)
{
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
    loop.exec();
}

bool saveWidget(QWidget *widget, const QString &path)
{
    if (!widget)
        return false;
    QCoreApplication::processEvents();
    const QPixmap pixmap = widget->grab();
    if (!pixmap.save(path)) {
        qWarning() << "Failed to save screenshot:" << path;
        return false;
    }
    qInfo() << "Saved screenshot:" << path << pixmap.size();
    return true;
}

bool transmit(CanSessionWidget *view, quint32 id, const QByteArray &bytes, bool isFd = false)
{
    if (!view || !view->connection())
        return false;
    CanMessage frame;
    frame.id = id;
    frame.type = CanFrameType::StandardData;
    frame.direction = CanDirection::Tx;
    frame.dlc = static_cast<uint8_t>(bytes.size());
    frame.isFd = isFd;
    frame.timestamp = QDateTime::currentDateTime();
    for (int i = 0; i < bytes.size() && i < 64; ++i)
        frame.data[i] = static_cast<uint8_t>(bytes.at(i));
    QString error;
    const bool sent = view->connection()->sendMessage(frame, &error);
    if (!sent)
        qWarning() << "Screenshot frame send failed:" << error;
    return sent;
}

void redactDbcPath(CanSessionWidget *view)
{
    if (QLineEdit *path = view->findChild<QLineEdit *>(QStringLiteral("dbcPathEdit")))
        path->setText(QStringLiteral("demo.dbc"));
}

CanSessionWidget *createView(MainWindow &window, int mockType, int channel,
                             bool canFd, const QString &title, const QString &dbcPath)
{
    if (auto *stack = window.findChild<QStackedWidget *>())
        stack->setCurrentIndex(1);
    auto *manager = window.findChild<CanManager *>();
    if (!manager)
        return nullptr;

    QString error;
    CanSessionWidget *view = manager->createSession(
        channel, CanBaudRate::BR_500K, canFd, mockType,
        QStringLiteral("MockCAN #%1").arg(channel),
        canFd ? CanDataBaudRate::BR_2M : CanDataBaudRate::None,
        title, &error);
    if (!view) {
        qWarning() << "Failed to create screenshot session:" << error;
        return nullptr;
    }

    if (!dbcPath.isEmpty() && !view->loadDbcFile(dbcPath, &error))
        qWarning() << "Failed to load screenshot DBC:" << error;
    if (!dbcPath.isEmpty())
        redactDbcPath(view);
    return view;
}

QString imagePath(const QString &outDir, const QString &base, const QString &localeSuffix)
{
    return QDir(outDir).filePath(base + QLatin1Char('_') + localeSuffix + QStringLiteral(".png"));
}

} // namespace

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    QApplication app(argc, argv);
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString repoRoot = QDir::cleanPath(QStringLiteral(UI_SCREENSHOT_REPO_ROOT));
    const QString sourceDir = QDir::cleanPath(QStringLiteral(UI_SCREENSHOT_SOURCE_DIR));
    QString outputDir = qEnvironmentVariable("UI_SCREENSHOT_OUT_DIR");
    if (outputDir.isEmpty())
        outputDir = QDir(repoRoot).filePath(QStringLiteral("build/ui-screenshots/out"));
    else
        outputDir = QDir::cleanPath(outputDir);
    const QString locale = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("zh_CN");
    const QString suffix = locale == QStringLiteral("en_US") ? QStringLiteral("en") : QStringLiteral("zh");
    QDir().mkpath(outputDir);
    // 每次生成都使用干净的演示会话历史，避免反复运行累积重复记录。
    QFile::remove(QDir(outputDir).filePath(QStringLiteral("session-manager.json")));
    const QString localAppData = QDir(appDir).filePath(QStringLiteral("appdata"));
    QDir().mkpath(localAppData);
    qputenv("APPDATA", localAppData.toLocal8Bit());
    qputenv("LOCALAPPDATA", localAppData.toLocal8Bit());
    QStandardPaths::setTestModeEnabled(true);
    QDir::setCurrent(repoRoot);

    app.setOrganizationName(QStringLiteral("QCanAnalyzerScreenshot"));
    app.setApplicationName(QStringLiteral("QCanAnalyzerScreenshot"));
    app.setApplicationVersion(QStringLiteral(APP_VERSION));
    app.setWindowIcon(QIcon(QStringLiteral(":/icon.png")));
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QFont font(QStringLiteral("Segoe UI"), 10);
    font.setStyleStrategy(QFont::PreferAntialias);
    font.setHintingPreference(QFont::PreferFullHinting);
    app.setFont(font);

    QFile styleFile(QStringLiteral(":/style.qss"));
    if (!styleFile.open(QFile::ReadOnly | QFile::Text))
        qWarning() << "Cannot open :/style.qss";
    else
        app.setStyleSheet(QString::fromUtf8(styleFile.readAll()));

    const QString dbcPath = QDir(sourceDir).filePath(QStringLiteral("demo.dbc"));
    const int mockType = static_cast<int>(CanAdapterType::MockCan);
    MainWindow window(locale);
    window.setAttribute(Qt::WA_DontShowOnScreen, true);
    window.resize(1440, 900);
    window.show();
    pumpEvents(250);
    const QString readyMessage = window.statusBar()->currentMessage();
    auto captureWindow = [&window, &readyMessage, &outputDir, &suffix](const QString &base) {
        // 截图工具无法写入真实的 qttest 会话历史目录，这里恢复应用正常的就绪提示。
        window.statusBar()->showMessage(readyMessage);
        saveWidget(&window, imagePath(outputDir, base, suffix));
    };
    captureWindow(QStringLiteral("welcome"));

    if (QAction *aboutAction = window.findChild<QAction *>(QStringLiteral("aboutAct"))) {
        QTimer::singleShot(150, [&]() {
            QWidget *dialog = QApplication::activeModalWidget();
            if (!dialog)
                return;
            dialog->setAttribute(Qt::WA_DontShowOnScreen, true);
            saveWidget(dialog, imagePath(outputDir, QStringLiteral("about"), suffix));
            if (auto *aboutDialog = qobject_cast<QDialog *>(dialog))
                aboutDialog->accept();
            else
                dialog->close();
        });
        aboutAction->trigger();
    }

    auto *manager = window.findChild<CanManager *>();
    if (manager) {
        SessionConfigDialog config(manager, &window);
        config.setAttribute(Qt::WA_DontShowOnScreen, true);
        config.resize(720, 600);
        if (auto *adapter = config.findChild<QComboBox *>(QStringLiteral("adapterCombo"))) {
            const int index = adapter->findData(mockType);
            if (index >= 0)
                adapter->setCurrentIndex(index);
        }
        if (auto *refresh = config.findChild<QPushButton *>(QStringLiteral("refreshBtn")))
            refresh->click();
        if (auto *device = config.findChild<QComboBox *>(QStringLiteral("deviceCombo"))) {
            if (device->count() > 0 && device->itemData(0).toInt() < 0 && device->count() > 1)
                device->setCurrentIndex(1);
        }
        if (auto *title = config.findChild<QLineEdit *>(QStringLiteral("titleEdit")))
            title->setText(QStringLiteral("CAN Demo"));
        if (auto *dbc = config.findChild<QLineEdit *>(QStringLiteral("dbcPathEdit")))
            dbc->setText(QStringLiteral("demo.dbc"));
        config.show();
        pumpEvents(120);
        saveWidget(&config, imagePath(outputDir, QStringLiteral("session_config"), suffix));
        config.close();
    }

    CanSessionWidget *classic = createView(
        window, mockType, 0, false, QStringLiteral("CAN Demo"), dbcPath);
    if (!classic)
        return 2;
    pumpEvents(200);
    transmit(classic, 0x321, QByteArray::fromHex("0102030405060708"));
    transmit(classic, 0x123, QByteArray::fromHex("2AF401BC7A12345A"));
    transmit(classic, 0x123, QByteArray::fromHex("2AF401BC"));
    transmit(classic, 0x123, QByteArray::fromHex("2AF401BC7A12345A"));
    pumpEvents(200);
    if (auto *tabs = classic->findChild<QTabWidget *>(QStringLiteral("mainTabWidget")))
        tabs->setCurrentIndex(0);
    captureWindow(QStringLiteral("session"));

    if (auto *tabs = classic->findChild<QTabWidget *>(QStringLiteral("mainTabWidget")))
        tabs->setCurrentIndex(1);
    if (auto *tree = classic->findChild<QTreeWidget *>(QStringLiteral("dbcSignalTree")))
        tree->expandAll();
    pumpEvents(250);
    captureWindow(QStringLiteral("dbc_tab"));

    if (auto *clear = classic->findChild<QPushButton *>(QStringLiteral("clearBtn")))
        clear->click();
    if (auto *id = classic->findChild<QLineEdit *>(QStringLiteral("sendIdEdit")))
        id->setText(QStringLiteral("0x123"));
    if (auto *hex = classic->findChild<QHexEdit *>())
        hex->setData(QByteArray::fromHex("DEADBEEF11223344"));
    if (auto *dlc = classic->findChild<QSpinBox *>(QStringLiteral("sendDlcSpin")))
        dlc->setValue(8);
    if (auto *count = classic->findChild<QSpinBox *>(QStringLiteral("sendFrameCountSpin")))
        count->setValue(4);
    if (auto *send = classic->findChild<QPushButton *>(QStringLiteral("sendBtn")))
        send->click();
    pumpEvents(250);
    if (auto *tabs = classic->findChild<QTabWidget *>(QStringLiteral("mainTabWidget")))
        tabs->setCurrentIndex(0);
    captureWindow(QStringLiteral("data_send"));

    CanMessage detailFrame;
    detailFrame.id = 0x123;
    detailFrame.type = CanFrameType::StandardData;
    detailFrame.direction = CanDirection::Rx;
    detailFrame.dlc = 8;
    detailFrame.timestamp = QDateTime::currentDateTime();
    const QByteArray detailPayload = QByteArray::fromHex("0001020304050607");
    for (int i = 0; i < detailPayload.size(); ++i)
        detailFrame.data[i] = static_cast<uint8_t>(detailPayload.at(i));
    const DbcDecodeResult detailDecode = classic->database()->decode(detailFrame);
    const DbcMessageDefinition *detailDefinition =
        classic->database()->findMessage(detailFrame.id, false);
    auto *detailDialog = new FrameSignalDialog(detailFrame, detailDecode,
                                               detailDefinition, nullptr);
    detailDialog->setAttribute(Qt::WA_DontShowOnScreen, true);
    detailDialog->resize(900, 360);
    detailDialog->show();
    pumpEvents(100);
    saveWidget(detailDialog, imagePath(outputDir, QStringLiteral("frame_signal_detail"), suffix));
    delete detailDialog;

    MainWindow fdWindow(locale);
    fdWindow.setAttribute(Qt::WA_DontShowOnScreen, true);
    fdWindow.resize(1440, 900);
    fdWindow.show();
    pumpEvents(250);
    const QString fdReadyMessage = fdWindow.statusBar()->currentMessage();
    CanSessionWidget *fd = createView(
        fdWindow, mockType, 1, true, QStringLiteral("CAN-FD Demo"), dbcPath);
    if (!fd)
        return 3;
    if (auto *hex = fd->findChild<QHexEdit *>())
        hex->setData(QByteArray(64, '\0'));
    pumpEvents(250);
    transmit(fd, 0x123, QByteArray::fromHex("2AF401BC7A12345A00000000"), true);
    pumpEvents(250);
    if (auto *tabs = fd->findChild<QTabWidget *>(QStringLiteral("mainTabWidget")))
        tabs->setCurrentIndex(0);
    fdWindow.statusBar()->showMessage(fdReadyMessage);
    saveWidget(&fdWindow, imagePath(outputDir, QStringLiteral("session_fd"), suffix));

    SessionManager records(QDir(outputDir).filePath(QStringLiteral("session-manager.json")));
    records.load();
    SessionViewConfig classicRecord = classic->viewConfig();
    classicRecord.viewTitle = QStringLiteral("CAN Demo");
    classicRecord.dbcPath = QStringLiteral("demo.dbc");
    records.addOrUpdateRecord(classicRecord,
                              QDateTime::currentDateTime().addSecs(-60), nullptr);
    SessionViewConfig fdRecord = fd->viewConfig();
    fdRecord.viewTitle = QStringLiteral("CAN-FD Demo");
    fdRecord.dbcPath = QStringLiteral("demo.dbc");
    records.addOrUpdateRecord(fdRecord, QDateTime::currentDateTime(), nullptr);
    SessionManagerDialog historyDialog(&records, &window);
    historyDialog.setAttribute(Qt::WA_DontShowOnScreen, true);
    historyDialog.resize(1100, 420);
    historyDialog.show();
    pumpEvents(150);
    saveWidget(&historyDialog, imagePath(outputDir, QStringLiteral("session_manager"), suffix));
    historyDialog.close();

    qInfo() << "Screenshots saved to" << outputDir;
    return 0;
}
