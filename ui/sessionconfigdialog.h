#ifndef SESSIONCONFIGDIALOG_H
#define SESSIONCONFIGDIALOG_H

#include "can/caninterface.h"
#include <QDialog>

class CanManager;

QT_BEGIN_NAMESPACE
namespace Ui { class SessionConfigDialog; }
QT_END_NAMESPACE

/// 新建会话时的参数配置对话框
class SessionConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SessionConfigDialog(CanManager *canManager, QWidget *parent = nullptr);
    ~SessionConfigDialog();

    /// 运行对话框，返回 true 表示用户点击了确定
    bool configure(int &channel, CanBaudRate &baud, bool &isCanFd,
                   CanDataBaudRate &dataBaud, int &adapterType, QString &deviceName,
                   QString &viewTitle, QString &dbcPath);

private slots:
    void onCanFdToggled(bool checked);
    void onAdapterChanged();
    void onDeviceChanged(int index);

protected:
    void changeEvent(QEvent *event) override;

private:
    void scanDevices();
    void refreshConnectionUi();
    QString currentDeviceName() const;

    Ui::SessionConfigDialog *ui;
    CanManager *m_canManager = nullptr;
    QString m_scanStatus;
};

#endif // SESSIONCONFIGDIALOG_H
