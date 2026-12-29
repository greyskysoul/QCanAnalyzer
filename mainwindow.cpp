#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "can/canmanager.h"
#include "ui/welcomewidget.h"
#include "ui/sessionconfigdialog.h"

#include <DockManager.h>
#include <DockWidget.h>
#include <DockAreaWidget.h>
#include <DockContainerWidget.h>
#include <DockSplitter.h>

#include <QMenuBar>
#include <QStatusBar>
#include <QAction>
#include <QActionGroup>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QStackedWidget>
#include <QApplication>
#include <QPixmap>
#include <QSplitter>
#include <QTranslator>
#include <QLibraryInfo>
#include <QDir>
#include <QTimer>

MainWindow::MainWindow(const QString &initialLang, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_currentLang(initialLang)
{
    ui->setupUi(this);

    // 必须先装翻译器，之后的 tr() 才能取到目标语言
    initLanguage(initialLang);

    // 页0 = 欢迎页，页1 = dock 区域
    m_stack = new QStackedWidget();
    setCentralWidget(m_stack);

    auto *welcomePage = new QWidget();
    auto *wl = new QVBoxLayout(welcomePage);
    wl->setContentsMargins(0, 0, 0, 0);
    m_stack->addWidget(welcomePage);

    auto *dockContainer = new QWidget();
    auto *dcl = new QVBoxLayout(dockContainer);
    dcl->setContentsMargins(0, 0, 0, 0);
    dcl->setSpacing(0);
    m_stack->addWidget(dockContainer);

    ads::CDockManager::setConfigFlag(ads::CDockManager::OpaqueSplitterResize, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::XmlCompressionEnabled, false);
    ads::CDockManager::setConfigFlag(ads::CDockManager::FocusHighlighting, true);
    // CDockManager 本身是 CDockContainerWidget，需手动加入布局
    m_dockManager = new ads::CDockManager(dockContainer);
    dcl->addWidget(m_dockManager);

    m_canManager = new CanManager(m_dockManager, this);
    connect(m_canManager, &CanManager::allSessionsClosed,
            this, &MainWindow::onAllSessionsClosed);

    setupMenuBar();
    setupStatusBar();

    setWindowTitle(tr("QCanAnalyzer %1 - CAN Bus Debug Tool").arg(APP_VERSION));
    resize(1280, 800);

    showWelcomePage();
}

MainWindow::~MainWindow()
{
    // 先清理 CAN 管理器（关闭所有会话、停止定时器），再删除 UI
    delete m_canManager;
    m_canManager = nullptr;
    delete ui;
}

void MainWindow::showWelcomePage()
{
    if (m_welcomeWidget) return;

    m_welcomeWidget = new WelcomeWidget();

    // 清掉上一个待销毁的实例，避免与新实例同时留在布局中
    QWidget *page0 = m_stack->widget(0);
    QLayout *layout = page0->layout();
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *w = item->widget())
            w->deleteLater();
        delete item;
    }
    layout->addWidget(m_welcomeWidget);

    m_stack->setCurrentIndex(0);

    connect(m_welcomeWidget, &WelcomeWidget::newSessionRequested,
            this, &MainWindow::onNewSession);
}

void MainWindow::hideWelcomePage()
{
    if (!m_welcomeWidget) return;

    m_welcomeWidget->deleteLater();
    m_welcomeWidget = nullptr;

    m_stack->setCurrentIndex(1);
}

void MainWindow::setupMenuBar()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("文件(&F)"));

    QAction *newSessionAct = new QAction(tr("新建会话(&N)"), this);
    newSessionAct->setShortcut(QKeySequence("Ctrl+N"));
    connect(newSessionAct, &QAction::triggered, this, &MainWindow::onNewSession);
    fileMenu->addAction(newSessionAct);

    QAction *closeAllAct = new QAction(tr("关闭所有会话"), this);
    connect(closeAllAct, &QAction::triggered, this, &MainWindow::onCloseAllSessions);
    fileMenu->addAction(closeAllAct);

    fileMenu->addSeparator();

    QAction *exitAct = new QAction(tr("退出(&X)"), this);
    exitAct->setShortcut(QKeySequence("Alt+F4"));
    connect(exitAct, &QAction::triggered, this, &QMainWindow::close);
    fileMenu->addAction(exitAct);

    QMenu *windowMenu = menuBar()->addMenu(tr("窗口(&W)"));

    QAction *tileHAct = new QAction(tr("水平平铺"), this);
    connect(tileHAct, &QAction::triggered, this, [this]() { tileDockAreas(Qt::Horizontal); });
    windowMenu->addAction(tileHAct);

    QAction *tileVAct = new QAction(tr("垂直平铺"), this);
    connect(tileVAct, &QAction::triggered, this, [this]() { tileDockAreas(Qt::Vertical); });
    windowMenu->addAction(tileVAct);

    windowMenu->addSeparator();

    QAction *unsplitAct = new QAction(tr("取消拆分"), this);
    connect(unsplitAct, &QAction::triggered, this, [this]() {
        QList<ads::CDockAreaWidget*> areas = m_dockManager->openedDockAreas();
        if (areas.size() < 2) return;
        ads::CDockAreaWidget *first = areas.first();
        for (int i = 1; i < areas.size(); ++i) {
            const auto docks = areas[i]->dockWidgets();
            for (auto *dw : docks)
                m_dockManager->addDockWidgetTabToArea(dw, first);
        }
    });
    windowMenu->addAction(unsplitAct);

    QMenu *helpMenu = menuBar()->addMenu(tr("帮助(&H)"));
    QAction *aboutAct = new QAction(tr("关于(&A)"), this);
    connect(aboutAct, &QAction::triggered, this, [this]() {
        QMessageBox about(this);
        about.setWindowTitle(tr("关于 QCanAnalyzer"));
        about.setIconPixmap(QPixmap(":/icon.png").scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        about.setText(tr("<h3>QCanAnalyzer v%1</h3>"
            "<p>CAN 总线调试分析工具</p>"
            "<p>PCAN &middot; gs_usb (candleLight) &middot; ZCANFD &middot; ZCAN &middot; SocketCAN</p>"
            "<p>CAN-FD 支持 &middot; 多通道识别 &middot; 帧间隔发送 &middot; 多会话停靠</p>"
            "<p style='color:gray;'>AI 生成项目 — GitHub Copilot (DeepSeek V4.1 Flash)</p>").arg(APP_VERSION));
        about.exec();
    });
    helpMenu->addAction(aboutAct);

    QMenu *langMenu = menuBar()->addMenu(tr("语言(&L)"));

    if (m_langGroup) {
        delete m_langGroup;
        m_langGroup = nullptr;
    }
    m_langGroup = new QActionGroup(this);
    m_langGroup->setExclusive(true);

    QAction *zhAct = new QAction(tr("中文"), m_langGroup);
    zhAct->setObjectName("langZhAct");
    zhAct->setCheckable(true);
    zhAct->setData("zh_CN");

    QAction *enAct = new QAction(tr("English"), m_langGroup);
    enAct->setObjectName("langEnAct");
    enAct->setCheckable(true);
    enAct->setData("en_US");

    langMenu->addAction(zhAct);
    langMenu->addAction(enAct);

    // 直接设置当前语言的勾选状态
    zhAct->setChecked(m_currentLang == "zh_CN");
    enAct->setChecked(m_currentLang == "en_US");

    connect(m_langGroup, &QActionGroup::triggered, this, [this](QAction *act) {
        switchLanguage(act->data().toString());
    });
}

void MainWindow::setupStatusBar()
{
    m_statusReadyMsg = tr("就绪  —  按 Ctrl+N 新建 CAN 会话");
    statusBar()->showMessage(m_statusReadyMsg);
}

/// 把当前所有会话改为水平/垂直平铺并均分尺寸
void MainWindow::tileDockAreas(Qt::Orientation orientation)
{
    const QList<ads::CDockAreaWidget*> areas = m_dockManager->openedDockAreas();

    QList<ads::CDockWidget*> allDocks;
    for (auto *a : areas)
        allDocks.append(a->dockWidgets());
    if (allDocks.size() < 2) return;

    const ads::DockWidgetArea area = (orientation == Qt::Horizontal)
        ? ads::RightDockWidgetArea : ads::BottomDockWidgetArea;

    ads::CDockAreaWidget *targetArea = areas.first();
    for (int i = 1; i < allDocks.size(); ++i)
        targetArea = m_dockManager->addDockWidget(area, allDocks[i], targetArea);

    auto *splitter = targetArea->parentSplitter();
    if (!splitter) return;

    const int count = splitter->count();
    const int total = (splitter->orientation() == Qt::Horizontal)
        ? splitter->width() : splitter->height();
    QList<int> sizes;
    for (int i = 0; i < count; ++i)
        sizes.append(total / count);
    splitter->setSizes(sizes);
}

void MainWindow::onNewSession()
{
    SessionConfigDialog dlg(m_canManager, this);
    int channel = 0;
    CanBaudRate baud = CanBaudRate::BR_500K;
    bool isCanFd = false;
    CanDataBaudRate dataBaud = CanDataBaudRate::None;
    int adapterType = 0;
    QString deviceName;
    QString viewTitle;
    QString dbcPath;

    if (!dlg.configure(channel, baud, isCanFd, dataBaud, adapterType, deviceName, viewTitle, dbcPath))
        return;

    QString error;
    CanSessionWidget *widget = m_canManager->createSession(
        channel, baud, isCanFd, adapterType, deviceName, dataBaud, viewTitle, &error);
    if (!widget) {
        QMessageBox::warning(this, tr("创建会话失败"),
                             error.isEmpty() ? tr("无法打开 CAN 设备") : error);
        if (!m_canManager->hasSessions())
            showWelcomePage();
        return;
    }

    if (!dbcPath.isEmpty()) {
        QString dbcError;
        if (!widget->loadDbcFile(dbcPath, &dbcError)) {
            QMessageBox::warning(
                this, tr("DBC 加载失败"),
                tr("已创建 raw 会话，但无法启用所选 DBC：\n%1\n\n%2\n\n可在 DBC 页重新选择文件或重试。")
                    .arg(QDir::toNativeSeparators(dbcPath),
                         dbcError.isEmpty() ? tr("未知错误") : dbcError));
        }
    }
    if (m_canManager->sessionCount() == 1 && m_welcomeWidget)
        hideWelcomePage();
    statusBar()->showMessage(
        tr("已创建会话 — 当前共 %1 个会话").arg(m_canManager->sessionCount()), 3000);
}

void MainWindow::onCloseAllSessions()
{
    QList<CanSessionWidget*> sessions = m_canManager->sessions();
    for (auto *s : sessions)
        m_canManager->closeSession(s->sessionId());
    statusBar()->showMessage(tr("所有会话已关闭"), 3000);
}

void MainWindow::onAllSessionsClosed()
{
    showWelcomePage();
    statusBar()->showMessage(m_statusReadyMsg);
}

void MainWindow::initLanguage(const QString &lang)
{
    // Qt 基础翻译
    m_qtTranslator = new QTranslator(this);
    QString qtTrPath = QLibraryInfo::location(QLibraryInfo::TranslationsPath);
    if (m_qtTranslator->load("qt_" + lang, qtTrPath)) {
        qApp->installTranslator(m_qtTranslator);
    }

    // 应用翻译 (外部文件优先于内置资源)
    m_appTranslator = new QTranslator(this);
    QString qmFile = "QCanAnalyzer_" + lang;
    if (m_appTranslator->load(qmFile, QDir(QApplication::applicationDirPath()).absolutePath())
        || m_appTranslator->load(qmFile, ":/translations")) {
        qApp->installTranslator(m_appTranslator);
    }
}

void MainWindow::switchLanguage(const QString &lang)
{
    if (lang == m_currentLang) return;
    m_currentLang = lang;

    // 将所有操作延迟到下一事件循环：避免在 QActionGroup::triggered
    // 信号处理期间修改 UI 造成菜单双勾选闪烁
    QTimer::singleShot(0, this, [this, lang]() {
        for (QAction *act : menuBar()->actions()) {
            if (QMenu *m = act->menu())
                m->hide();
        }

        if (m_appTranslator) {
            qApp->removeTranslator(m_appTranslator);
            delete m_appTranslator;
            m_appTranslator = nullptr;
        }
        if (m_qtTranslator) {
            qApp->removeTranslator(m_qtTranslator);
            delete m_qtTranslator;
            m_qtTranslator = nullptr;
        }

        initLanguage(lang);

        menuBar()->clear();
        setupMenuBar();

        m_statusReadyMsg = tr("就绪  —  按 Ctrl+N 新建 CAN 会话");
        if (!m_canManager->hasSessions())
            statusBar()->showMessage(m_statusReadyMsg);

        setWindowTitle(tr("QCanAnalyzer %1 - CAN Bus Debug Tool").arg(APP_VERSION));
    });
}
