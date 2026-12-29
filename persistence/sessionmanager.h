#ifndef SESSIONMANAGER_H
#define SESSIONMANAGER_H

#include "can/sessionviewconfig.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

struct SessionRecord {
    QString id;
    SessionViewConfig config;
    QDateTime lastOpened;
};

/// 会话历史的持久化管理（应用配置目录下的独立 JSON）。
///
/// 只管理会话配置/记录，不持有运行中的视图，也不管理 CAN 帧历史。
class SessionManager
{
    Q_DECLARE_TR_FUNCTIONS(SessionManager)
public:
    enum class LoadStatus {
        Ok,
        NotFound,
        Incompatible,
        ReadError
    };

    struct LoadResult {
        LoadStatus status = LoadStatus::NotFound;
        QString error;
        int schemaVersion = 0;
        bool migrated = false;
    };

    explicit SessionManager(const QString &filePath = QString());

    static QString defaultFilePath();

    const QString &filePath() const { return m_filePath; }
    void setFilePath(const QString &filePath);

    bool isPersistenceEnabled() const { return m_persistenceEnabled; }
    void setPersistenceEnabled(bool enabled) { m_persistenceEnabled = enabled; }

    /// 读取文件；不兼容或读取失败时不会修改磁盘文件。
    LoadResult load();
    bool save(QString *error = nullptr) const;

    /// 在会话历史文件所在目录查找应用生成且可加载的兼容备份。
    QStringList compatibleBackups() const;
    /// 使用兼容备份恢复记录：先备份当前（不兼容的）主文件，再写入备份内容。
    bool restoreFromBackup(const QString &backupPath, QString *error = nullptr);
    /// 备份当前主文件（若存在）并重建为空的会话历史 JSON。
    bool backupAndReset(QString *backupPath = nullptr, QString *error = nullptr);

    const QVector<SessionRecord> &records() const { return m_records; }
    const SessionRecord *findRecord(const QString &id) const;

    /// 新增或更新记录；记录 id 取 config.viewId。
    bool addOrUpdateRecord(const SessionViewConfig &config,
                           const QDateTime &lastOpened = QDateTime::currentDateTime(),
                           QString *error = nullptr);
    /// 只更新已存在的记录；用于关闭视图时保存最新配置，不会复活已删除记录。
    bool updateRecordConfig(const SessionViewConfig &config, QString *error = nullptr);
    bool removeRecord(const QString &id, QString *error = nullptr);

private:
    QJsonObject serialize() const;

    QString m_filePath;
    QVector<SessionRecord> m_records;
    bool m_persistenceEnabled = true;
};

#endif // SESSIONMANAGER_H
