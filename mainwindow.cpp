#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "can/canmanager.h"
#include "persistence/sessionmanager.h"
#include "persistence/workspacefile.h"
#include "ui/welcomewidget.h"
#include "ui/sessionconfigdialog.h"
#include "ui/persistencecontroller.h"
#include "ui/sessionmanagerdialog.h"
#include "ui/materialstyle.h"

#include <DockManager.h>
#include <DockWidget.h>
#include <DockAreaWidget.h>
#include <DockContainerWidget.h>
#include <DockSplitter.h>

#include <QMenuBar>
#include <QStatusBar>
#include <QAction>
#include <QActionGroup>
#include <QIcon>
#include <QMessageBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QVBoxLayout>
#include <QStackedWidget>
#include <QApplication>
#include <QPixmap>
#include <QSplitter>
#include <QTranslator>
#include <QLibraryInfo>
#include <QDir>
#include <QTimer>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QEvent>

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
    // 标签关闭按钮使用 QToolButton，避免被全局 Material QPushButton 样式影响。
    ads::CDockManager::setConfigFlag(ads::CDockManager::TabCloseButtonIsToolButton, true);
    // CDockManager 本身是 CDockContainerWidget，需手动加入布局
    m_dockManager = new ads::CDockManager(dockContainer);
    dcl->addWidget(m_dockManager);

    m_canManager = new CanManager(m_dockManager, this);
    connect(m_canManager, &CanManager::allSessionsClosed,
            this, &MainWindow::onAllSessionsClosed);
    connect(m_canManager, &CanManager::sessionCreated,
            this, &MainWindow::onSessionCreated);
    connect(m_canManager, &CanManager::sessionClosing,
            this, &MainWindow::onSessionClosing);

    m_sessionManager = new SessionManager(SessionManager::defaultFilePath());
    m_persistence = new PersistenceController(
        m_canManager, m_dockManager, this, this);
    QTimer::singleShot(0, this, &MainWindow::loadSessionHistory);

    setupMenuBar();
    setupStatusBar();

    updateWindowTitle();
    resize(1280, 800);

    showWelcomePage();
}

MainWindow::~MainWindow()
{
    // 先清理 CAN 管理器（关闭所有会话、停止定时器），再删除 UI
    delete m_canManager;
    m_canManager = nullptr;
    delete m_sessionManager;
    m_sessionManager = nullptr;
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
    connect(m_welcomeWidget, &WelcomeWidget::loadWorkspaceRequested,
            this, &MainWindow::onOpenWorkspace);
    connect(m_welcomeWidget, &WelcomeWidget::openSessionRequested,
            this, &MainWindow::onOpenSessionManager);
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
    newSessionAct->setIcon(QIcon(QStringLiteral(":/resources/welcome/new_session_menu.png")));
    newSessionAct->setShortcut(QKeySequence("Ctrl+N"));
    connect(newSessionAct, &QAction::triggered, this, &MainWindow::onNewSession);
    fileMenu->addAction(newSessionAct);

    QAction *sessionManagerAct = new QAction(tr("会话管理器…"), this);
    sessionManagerAct->setIcon(QIcon(QStringLiteral(":/resources/welcome/session_manager.png")));
    connect(sessionManagerAct, &QAction::triggered,
            this, &MainWindow::onOpenSessionManager);
    fileMenu->addAction(sessionManagerAct);

    fileMenu->addSeparator();

    QAction *openWorkspaceAct = new QAction(tr("打开工作区…"), this);
    openWorkspaceAct->setIcon(QIcon(QStringLiteral(":/resources/welcome/workspace.png")));
    openWorkspaceAct->setShortcut(QKeySequence::Open);
    connect(openWorkspaceAct, &QAction::triggered,
            this, &MainWindow::onOpenWorkspace);
    fileMenu->addAction(openWorkspaceAct);

    m_saveWorkspaceAction = new QAction(tr("保存工作区"), this);
    m_saveWorkspaceAction->setShortcut(QKeySequence::Save);
    connect(m_saveWorkspaceAction, &QAction::triggered,
            this, &MainWindow::onSaveWorkspace);
    fileMenu->addAction(m_saveWorkspaceAction);

    m_saveWorkspaceAsAction = new QAction(tr("工作区另存为…"), this);
    m_saveWorkspaceAsAction->setShortcut(QKeySequence::SaveAs);
    connect(m_saveWorkspaceAsAction, &QAction::triggered,
            this, &MainWindow::onSaveWorkspaceAs);
    fileMenu->addAction(m_saveWorkspaceAsAction);
    updateWorkspaceSaveActions();

    fileMenu->addSeparator();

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
    aboutAct->setObjectName(QStringLiteral("aboutAct"));
    connect(aboutAct, &QAction::triggered, this, [this]() {
        QDialog about(this);
        about.setWindowTitle(tr("关于 QCanAnalyzer"));
        about.setFixedWidth(640);
        about.setStyleSheet(QStringLiteral(
            "QDialog { background:#f4f7fb; }"
            "QFrame#aboutCard { background:#ffffff; border:1px solid #e8eaed; border-radius:12px; }"
            "QLabel#aboutTitle { color:#202124; font-size:21px; font-weight:600; }"
            "QLabel#aboutSubtitle { color:#5f6368; font-size:12px; }"
            "QLabel#aboutVersion { color:#01579b; background:#e1f5fe; border-radius:10px; padding:5px 9px; font-weight:600; }"
            "QLabel#aboutSectionTitle { color:#5f6368; font-weight:600; }"
            "QLabel#aboutBody { color:#3c4043; }"
            "QLabel#aboutRepoLink { color:#039be5; background:#f8f9fa; border-radius:6px; padding:10px; }"
            "QLabel#aboutRepoLink a { color:#039be5; text-decoration:none; }"
            "QLabel#aboutRepoLink a:hover { text-decoration:underline; }"
            "QLabel#aboutContribute { color:#5f6368; background:#f8f9fa; border-radius:6px; padding:10px; }"
            "QPlainTextEdit#aboutThirdParty { color:#3c4043; background:#f8f9fa; border:1px solid #e8eaed;"
            " border-radius:6px; padding:8px; font-size:12px; }"));

        auto *rootLayout = new QVBoxLayout(&about);
        rootLayout->setContentsMargins(18, 18, 18, 14);
        rootLayout->setSpacing(12);

        auto *card = new QFrame(&about);
        card->setObjectName(QStringLiteral("aboutCard"));
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(22, 20, 22, 20);
        cardLayout->setSpacing(12);

        auto *headerLayout = new QHBoxLayout;
        headerLayout->setSpacing(14);
        auto *iconLabel = new QLabel(card);
        iconLabel->setFixedSize(56, 56);
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setPixmap(QPixmap(QStringLiteral(":/icon.png"))
                                 .scaled(52, 52, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        headerLayout->addWidget(iconLabel);

        auto *identityLayout = new QVBoxLayout;
        identityLayout->setSpacing(3);
        auto *titleLabel = new QLabel(tr("QCanAnalyzer"), card);
        titleLabel->setObjectName(QStringLiteral("aboutTitle"));
        auto *subtitleLabel = new QLabel(tr("CAN 总线调试分析工具"), card);
        subtitleLabel->setObjectName(QStringLiteral("aboutSubtitle"));
        identityLayout->addWidget(titleLabel);
        identityLayout->addWidget(subtitleLabel);
        headerLayout->addLayout(identityLayout, 1);

        auto *versionLabel = new QLabel(tr("版本 %1").arg(APP_VERSION), card);
        versionLabel->setObjectName(QStringLiteral("aboutVersion"));
        versionLabel->setAlignment(Qt::AlignCenter);
        headerLayout->addWidget(versionLabel, 0, Qt::AlignTop);
        cardLayout->addLayout(headerLayout);

        auto *separator = new QFrame(card);
        separator->setFrameShape(QFrame::HLine);
        separator->setStyleSheet(QStringLiteral("color:#e8eaed;"));
        cardLayout->addWidget(separator);

        auto *devicesTitle = new QLabel(tr("支持设备"), card);
        devicesTitle->setObjectName(QStringLiteral("aboutSectionTitle"));
        auto *devicesLabel = new QLabel(
            tr("PCAN · gs_usb (candleLight) · ZCANFD · ZCAN · SocketCAN"), card);
        devicesLabel->setObjectName(QStringLiteral("aboutBody"));
        devicesLabel->setWordWrap(true);
        cardLayout->addWidget(devicesTitle);
        cardLayout->addWidget(devicesLabel);

        auto *featuresTitle = new QLabel(tr("主要功能"), card);
        featuresTitle->setObjectName(QStringLiteral("aboutSectionTitle"));
        auto *featuresLabel = new QLabel(
            tr("多会话管理 · CAN-FD · 实时 DBC 解析 · 历史回溯"), card);
        featuresLabel->setObjectName(QStringLiteral("aboutBody"));
        featuresLabel->setWordWrap(true);
        cardLayout->addWidget(featuresTitle);
        cardLayout->addWidget(featuresLabel);

        auto *thirdPartyTitle = new QLabel(tr("第三方库与著作权"), card);
        thirdPartyTitle->setObjectName(QStringLiteral("aboutSectionTitle"));
        auto *thirdPartyText = new QPlainTextEdit(card);
        thirdPartyText->setObjectName(QStringLiteral("aboutThirdParty"));
        thirdPartyText->setAccessibleName(tr("第三方库与著作权"));
        thirdPartyText->setReadOnly(true);
        thirdPartyText->setLineWrapMode(QPlainTextEdit::WidgetWidth);
        thirdPartyText->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        thirdPartyText->setFixedHeight(260);
        thirdPartyText->setPlainText(QStringList{
            tr("本软件使用以下第三方库（按上游许可证整理）："),
            tr("• Qt 5.15 — © The Qt Company Ltd.；LGPL v3 / GPL v3 或商业许可"),
            tr("• Qt Advanced Docking System 4.5.0 — © 2017 Uwe Kindler；LGPL v2.1+"),
            tr("• qhexedit2 — © 2010-2025 Winfried Simon；LGPL v2.1+"),
            tr("• dbclib — © 2021 Ingemar Hedvall；MIT（Bison 生成代码：GPL v3 + 特殊例外；Flex 生成代码：BSD 风格许可）"),
            tr("• candle API — © 2016 Hubert Denkmair；LGPL v3+"),
            tr("• CandleApiDriver（源自 cangaroo）— © 2016 Hubert Denkmair；GPL v2+"),
            tr("随附 DLL 的著作权："),
            tr("• PCANBasic.dll — © 2026 PEAK-System Technik GmbH。保留所有权利。"),
            tr("• ControlCAN.dll / ControlCANFD.dll — © 珠海创芯科技有限公司。保留所有权利。"),
            tr("上述 DLL 的知识产权归各自厂商所有，不属于本项目 MIT 许可证授权范围；使用及再分发须遵循相应厂商条款。")
        }.join(QLatin1Char('\n')));
        cardLayout->addWidget(thirdPartyTitle);
        cardLayout->addWidget(thirdPartyText);

        auto *repoLabel = new QLabel(
            tr("GitHub 项目：<a href=\"%1\">github.com/greyskysoul/QCanAnalyzer</a>")
                .arg(QStringLiteral("https://github.com/greyskysoul/QCanAnalyzer")), card);
        repoLabel->setObjectName(QStringLiteral("aboutRepoLink"));
        repoLabel->setTextFormat(Qt::RichText);
        repoLabel->setOpenExternalLinks(true);
        repoLabel->setTextInteractionFlags(Qt::TextBrowserInteraction);
        cardLayout->addWidget(repoLabel);

        auto *contributeLabel = new QLabel(
            tr("欢迎提交 Issue 与 PR，一起改进 QCanAnalyzer。"), card);
        contributeLabel->setObjectName(QStringLiteral("aboutContribute"));
        contributeLabel->setWordWrap(true);
        cardLayout->addWidget(contributeLabel);
        rootLayout->addWidget(card);

        auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok, &about);
        MaterialStyle::setButtonVariant(buttonBox->button(QDialogButtonBox::Ok),
                                        MaterialStyle::ButtonVariant::Filled);
        connect(buttonBox, &QDialogButtonBox::accepted, &about, &QDialog::accept);
        rootLayout->addWidget(buttonBox);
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

void MainWindow::updateWorkspaceSaveActions()
{
    const bool enabled = m_canManager && m_canManager->hasSessions();
    if (m_saveWorkspaceAction)
        m_saveWorkspaceAction->setEnabled(enabled);
    if (m_saveWorkspaceAsAction)
        m_saveWorkspaceAsAction->setEnabled(enabled);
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
    if (m_sessionManager) {
        m_sessionManager->addOrUpdateRecord(
            widget->viewConfig(), QDateTime::currentDateTime(), nullptr);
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
    updateWorkspaceSaveActions();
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

        updateWindowTitle();
    });
}

void MainWindow::updateWindowTitle()
{
    QString title = tr("QCanAnalyzer %1 - CAN Bus Debug Tool").arg(APP_VERSION);
    if (!m_workspacePath.isEmpty())
        title += tr(" - 工作区：%1").arg(QFileInfo(m_workspacePath).fileName());
    setWindowTitle(title);
}

void MainWindow::loadSessionHistory()
{
    if (!m_sessionManager)
        return;

    const SessionManager::LoadResult result = m_sessionManager->load();
    if (result.status == SessionManager::LoadStatus::Ok) {
        if (result.migrated)
            m_sessionManager->save();
        return;
    }
    if (result.status == SessionManager::LoadStatus::NotFound)
        return;

    if (result.status == SessionManager::LoadStatus::ReadError) {
        m_sessionManager->setPersistenceEnabled(false);
        QMessageBox::warning(
            this, tr("会话历史读取失败"),
            tr("无法读取会话历史文件：\n%1\n\n%2\n\n本次运行不会修改该文件。")
                .arg(QDir::toNativeSeparators(m_sessionManager->filePath()),
                     result.error));
        return;
    }

    const QStringList backups = m_sessionManager->compatibleBackups();
    if (!backups.isEmpty()) {
        bool ok = false;
        const QString chosen = QInputDialog::getItem(
            this, tr("会话历史版本不兼容"),
            tr("会话历史文件由更新版本创建或无法转换：\n%1\n\n%2\n\n找到以下兼容备份，请选择要使用的备份（取消则不使用备份）：")
                .arg(QDir::toNativeSeparators(m_sessionManager->filePath()),
                     result.error),
            backups, 0, false, &ok);
        if (ok && !chosen.isEmpty()) {
            QString error;
            if (m_sessionManager->restoreFromBackup(chosen, &error)) {
                statusBar()->showMessage(tr("已从兼容备份恢复会话历史"), 4000);
            } else {
                QMessageBox::warning(
                    this, tr("恢复会话历史失败"),
                    error.isEmpty() ? tr("未知错误") : error);
            }
            return;
        }
    }

    const auto reply = QMessageBox::question(
        this, tr("会话历史文件不兼容"),
        tr("无法加载会话历史文件：\n%1\n\n%2\n\n是否先备份原文件，再新建空的会话历史？\n选择“否”将保留原文件，并在本次运行中禁用会话历史写入。")
            .arg(QDir::toNativeSeparators(m_sessionManager->filePath()),
                 result.error),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        QString backupPath;
        QString error;
        if (m_sessionManager->backupAndReset(&backupPath, &error)) {
            statusBar()->showMessage(
                tr("已备份原会话历史并新建：%1")
                    .arg(QDir::toNativeSeparators(backupPath)),
                5000);
        } else {
            QMessageBox::warning(
                this, tr("会话历史备份失败"),
                error.isEmpty() ? tr("未知错误") : error);
            m_sessionManager->setPersistenceEnabled(false);
        }
    } else {
        m_sessionManager->setPersistenceEnabled(false);
        statusBar()->showMessage(tr("会话历史写入已禁用（原文件未修改）"), 5000);
    }
}

void MainWindow::onSessionCreated(int sessionId)
{
    if (!m_sessionManager || !m_canManager)
        return;
    CanSessionWidget *widget = m_canManager->session(sessionId);
    if (!widget)
        return;
    updateWorkspaceSaveActions();
    QString error;
    if (!m_sessionManager->addOrUpdateRecord(
            widget->viewConfig(), QDateTime::currentDateTime(), &error)
        && !error.isEmpty()) {
        statusBar()->showMessage(tr("会话历史保存失败：%1").arg(error), 5000);
    }
}

void MainWindow::onSessionClosing(int sessionId, const SessionViewConfig &config)
{
    Q_UNUSED(sessionId);
    if (!m_sessionManager)
        return;
    QString error;
    if (!m_sessionManager->updateRecordConfig(config, &error) && !error.isEmpty())
        statusBar()->showMessage(tr("会话历史保存失败：%1").arg(error), 5000);
}

void MainWindow::onOpenWorkspace()
{
    const QString startDirectory = m_workspacePath.isEmpty()
        ? QDir::homePath() : QFileInfo(m_workspacePath).absolutePath();
    const QString filePath = QFileDialog::getOpenFileName(
        this, tr("打开工作区"), startDirectory,
        tr("QCanAnalyzer 工作区 (*.json);;所有文件 (*)"));
    if (filePath.isEmpty())
        return;
    openWorkspaceFile(filePath);
}

void MainWindow::onSaveWorkspace()
{
    if (!m_canManager || !m_canManager->hasSessions()) {
        statusBar()->showMessage(tr("没有活动会话，无法保存工作区"), 3000);
        return;
    }
    if (m_workspacePath.isEmpty()) {
        onSaveWorkspaceAs();
        return;
    }
    QString error;
    if (!saveWorkspaceTo(m_workspacePath, &error)) {
        QMessageBox::warning(this, tr("保存工作区失败"),
                             error.isEmpty() ? tr("未知错误") : error);
    }
}

void MainWindow::onSaveWorkspaceAs()
{
    if (!m_canManager || !m_canManager->hasSessions()) {
        statusBar()->showMessage(tr("没有活动会话，无法保存工作区"), 3000);
        return;
    }
    const QString startDirectory = m_workspacePath.isEmpty()
        ? QDir::homePath() : QFileInfo(m_workspacePath).absolutePath();
    QString filePath = QFileDialog::getSaveFileName(
        this, tr("保存工作区"),
        QDir(startDirectory).filePath(QStringLiteral("workspace.json")),
        tr("QCanAnalyzer 工作区 (*.json);;所有文件 (*)"));
    if (filePath.isEmpty())
        return;
    if (QFileInfo(filePath).suffix().isEmpty())
        filePath += QStringLiteral(".json");
    QString error;
    if (!saveWorkspaceTo(filePath, &error)) {
        QMessageBox::warning(this, tr("保存工作区失败"),
                             error.isEmpty() ? tr("未知错误") : error);
    }
}

bool MainWindow::saveWorkspaceTo(const QString &filePath, QString *error)
{
    if (!m_canManager || !m_canManager->hasSessions()) {
        if (error)
            *error = tr("没有活动会话，无法保存工作区");
        return false;
    }
    if (!m_persistence) {
        if (error)
            *error = tr("持久化模块未初始化");
        return false;
    }

    WorkspaceData data;
    data.views = m_persistence->currentViewConfigs();
    data.dockStateXml = QString::fromUtf8(m_persistence->saveDockState());

    QString localError;
    if (!WorkspaceFile::save(filePath, data, &localError)) {
        if (error)
            *error = localError;
        return false;
    }

    m_workspacePath = QFileInfo(filePath).absoluteFilePath();
    updateWindowTitle();
    statusBar()->showMessage(
        tr("工作区已保存：%1").arg(QDir::toNativeSeparators(m_workspacePath)), 4000);
    return true;
}

bool MainWindow::openWorkspaceFile(const QString &filePath)
{
    if (!m_persistence || !m_canManager)
        return false;

    const WorkspaceFile::LoadResult result = WorkspaceFile::load(filePath);
    if (result.status == WorkspaceFile::LoadStatus::NotFound
        || result.status == WorkspaceFile::LoadStatus::ReadError) {
        QMessageBox::warning(
            this, tr("无法打开工作区"),
            result.error.isEmpty() ? tr("文件不存在或无法读取") : result.error);
        return false;
    }
    if (result.status == WorkspaceFile::LoadStatus::Incompatible) {
        const QStringList backups =
            WorkspaceFile::compatibleBackups(QFileInfo(filePath).absolutePath());
        if (!backups.isEmpty()) {
            bool ok = false;
            const QString chosen = QInputDialog::getItem(
                this, tr("工作区版本不兼容"),
                tr("无法加载工作区文件：\n%1\n\n%2\n\n找到以下兼容备份，请选择要使用的备份（取消则不使用备份）：")
                    .arg(QDir::toNativeSeparators(filePath), result.error),
                backups, 0, false, &ok);
            if (ok && !chosen.isEmpty())
                return openWorkspaceFile(chosen);
        }
        QMessageBox::warning(
            this, tr("无法打开工作区"),
            tr("无法加载工作区文件：\n%1\n\n%2\n\n原文件未被修改。")
                .arg(QDir::toNativeSeparators(filePath), result.error));
        return false;
    }

    QVector<SessionViewConfig> configs = result.data.views;
    if (!m_persistence->preflightEndpoints(&configs))
        return false;

    if (m_canManager->hasSessions()) {
        const auto reply = QMessageBox::question(
            this, tr("载入工作区"),
            tr("载入工作区会关闭当前全部 %1 个会话，并替换为工作区中的 %2 个会话。"
               "当前会话中尚未保存的数据可能丢失。确定继续吗？")
                .arg(m_canManager->sessionCount())
                .arg(configs.size()),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (reply != QMessageBox::Yes)
            return false;
    }

    const QList<CanSessionWidget *> sessions = m_canManager->sessions();
    for (CanSessionWidget *session : sessions)
        m_canManager->closeSession(session->sessionId());
    // 让旧视图与 dock 立即完成延迟销毁，避免与随后的布局恢复互相干扰。
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    const QByteArray dockState = result.data.dockStateXml.toUtf8();
    const PersistenceController::RestoreReport report =
        m_persistence->restoreViews(configs, dockState);
    if (m_sessionManager) {
        const QList<CanSessionWidget *> restoredSessions = m_canManager->sessions();
        for (CanSessionWidget *session : restoredSessions) {
            m_sessionManager->addOrUpdateRecord(
                session->viewConfig(), QDateTime::currentDateTime(), nullptr);
        }
    }
    if (report.restored > 0)
        hideWelcomePage();
    else
        showWelcomePage();

    if (!report.errors.isEmpty()) {
        QMessageBox::warning(this, tr("工作区恢复提示"),
                             report.errors.join(QStringLiteral("\n\n")));
    }

    m_workspacePath = QFileInfo(filePath).absoluteFilePath();
    updateWindowTitle();
    statusBar()->showMessage(
        tr("已打开工作区：%1（恢复 %2 个会话，跳过 %3 个）")
            .arg(QFileInfo(filePath).fileName())
            .arg(report.restored)
            .arg(report.skipped),
        5000);
    return true;
}

void MainWindow::onOpenSessionManager()
{
    if (!m_sessionManager)
        return;
    SessionManagerDialog dialog(m_sessionManager, this);
    const int result = dialog.exec();
    if (result == SessionManagerDialog::NewSessionAction) {
        onNewSession();
        return;
    }
    if (result == SessionManagerDialog::OpenRecordAction)
        openSessionRecord(dialog.selectedRecordId());
}

void MainWindow::openSessionRecord(const QString &recordId)
{
    if (!m_sessionManager || !m_persistence || !m_canManager)
        return;
    const SessionRecord *record = m_sessionManager->findRecord(recordId);
    if (!record)
        return;

    SessionViewConfig config = record->config;
    config.viewId = record->id;
    if (CanSessionWidget *existing = m_canManager->sessionByViewId(config.viewId)) {
        m_canManager->activateSession(existing->sessionId());
        m_sessionManager->addOrUpdateRecord(
            existing->viewConfig(), QDateTime::currentDateTime(), nullptr);
        return;
    }

    QVector<SessionViewConfig> configs{config};
    if (!m_persistence->preflightEndpoints(&configs) || configs.isEmpty())
        return;

    const PersistenceController::RestoreReport report =
        m_persistence->restoreViews(configs);
    if (report.restored > 0)
        hideWelcomePage();
    if (!report.errors.isEmpty()) {
        QMessageBox::warning(this, tr("打开会话提示"),
                             report.errors.join(QStringLiteral("\n\n")));
    } else if (report.restored > 0) {
        statusBar()->showMessage(tr("已打开历史会话"), 4000);
    }

    if (!configs.isEmpty()) {
        if (CanSessionWidget *widget =
                m_canManager->sessionByViewId(configs.first().viewId)) {
            m_sessionManager->addOrUpdateRecord(
                widget->viewConfig(), QDateTime::currentDateTime(), nullptr);
        }
    }
}
