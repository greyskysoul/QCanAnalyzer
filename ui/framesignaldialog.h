#ifndef FRAMESIGNALDIALOG_H
#define FRAMESIGNALDIALOG_H

#include "can/canmessage.h"
#include "dbc/dbcdatabase.h"

#include <QDialog>

class QLabel;
class QPlainTextEdit;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;

/// 单帧信号详情窗口。
///
/// 只展示传入帧/解码结果中成功解出的信号；CAN 帧原始信息放在可展开区域。
/// 双击某个信号会发出 signalActivated，由会话视图切换到 DBC Tab 并定位高亮。
class FrameSignalDialog : public QDialog
{
    Q_OBJECT

public:
    FrameSignalDialog(const CanMessage &frame,
                      const DbcDecodeResult &decode,
                      const DbcMessageDefinition *definition,
                      QWidget *parent = nullptr);

    const CanMessage &frame() const { return m_frame; }
    const DbcDecodeResult &decodeResult() const { return m_decode; }

signals:
    void signalActivated(quint32 id, bool extended, const QString &signalName);

private slots:
    void onSignalDoubleClicked(QTreeWidgetItem *item, int column);
    void onRawInfoToggled(bool checked);

private:
    void buildUi();
    void populateSignals();
    void populateRawInfo();
    QString frameFormatText() const;
    QString statusTitle() const;

    CanMessage m_frame;
    DbcDecodeResult m_decode;
    DbcMessageDefinition m_definition;
    bool m_hasDefinition = false;

    QLabel *m_summaryLabel = nullptr;
    QLabel *m_warningLabel = nullptr;
    QLabel *m_emptyLabel = nullptr;
    QTreeWidget *m_signalTree = nullptr;
    QToolButton *m_rawInfoToggle = nullptr;
    QPlainTextEdit *m_rawInfoEdit = nullptr;
};

#endif // FRAMESIGNALDIALOG_H
