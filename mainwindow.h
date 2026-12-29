#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "can/sessionviewconfig.h"

#include <QMainWindow>
#include <QTranslator>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class QStackedWidget;
class QAction;
class QActionGroup;
namespace ads { class CDockManager; }
class CanManager;
class WelcomeWidget;
class SessionManager;
class PersistenceController;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(const QString &initialLang, QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onNewSession();
    void onCloseAllSessions();
    void onAllSessionsClosed();
    void onOpenSessionManager();
    void onOpenWorkspace();
    void onSaveWorkspace();
    void onSaveWorkspaceAs();
    void onSessionCreated(int sessionId);
    void onSessionClosing(int sessionId, const SessionViewConfig &config);
    void loadSessionHistory();

private:
    void setupMenuBar();
    void updateWorkspaceSaveActions();
    void setupStatusBar();
    void showWelcomePage();
    void hideWelcomePage();
    void initLanguage(const QString &lang);
    void switchLanguage(const QString &lang);
    void tileDockAreas(Qt::Orientation orientation);
    bool openWorkspaceFile(const QString &filePath);
    bool saveWorkspaceTo(const QString &filePath, QString *error = nullptr);
    void openSessionRecord(const QString &recordId);
    void updateWindowTitle();

    Ui::MainWindow *ui;
    QStackedWidget *m_stack = nullptr;
    ads::CDockManager *m_dockManager = nullptr;
    CanManager *m_canManager = nullptr;
    WelcomeWidget *m_welcomeWidget = nullptr;
    SessionManager *m_sessionManager = nullptr;
    PersistenceController *m_persistence = nullptr;
    QString m_workspacePath;
    QAction *m_saveWorkspaceAction = nullptr;
    QAction *m_saveWorkspaceAsAction = nullptr;

    QString      m_currentLang;
    QTranslator *m_appTranslator = nullptr;
    QTranslator *m_qtTranslator = nullptr;
    QActionGroup *m_langGroup = nullptr;

    QString m_statusReadyMsg; // 需随语言切换重新生成
};
#endif // MAINWINDOW_H
