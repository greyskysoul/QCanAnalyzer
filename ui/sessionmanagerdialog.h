#ifndef SESSIONMANAGERDIALOG_H
#define SESSIONMANAGERDIALOG_H

#include <QDialog>

class QLabel;
class QPushButton;
class QTableWidget;
class SessionManager;

/// 会话历史管理对话框：新建会话、打开或删除历史会话记录。
class SessionManagerDialog : public QDialog
{
    Q_OBJECT

public:
    enum Action {
        NoAction = 0,
        NewSessionAction = 1,
        OpenRecordAction = 2
    };

    explicit SessionManagerDialog(SessionManager *manager, QWidget *parent = nullptr);

    QString selectedRecordId() const { return m_selectedRecordId; }

private slots:
    void onNewClicked();
    void onOpenClicked();
    void onDeleteClicked();
    void onSelectionChanged();

private:
    void refresh();
    void updateButtons();
    void setSelectedRecordId(const QString &id) { m_selectedRecordId = id; }

    SessionManager *m_manager = nullptr;
    QTableWidget *m_table = nullptr;
    QPushButton *m_newButton = nullptr;
    QPushButton *m_openButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
    QPushButton *m_closeButton = nullptr;
    QLabel *m_emptyLabel = nullptr;
    QLabel *m_noticeLabel = nullptr;
    QString m_selectedRecordId;
};

#endif // SESSIONMANAGERDIALOG_H
