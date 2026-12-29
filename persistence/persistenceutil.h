#ifndef PERSISTENCEUTIL_H
#define PERSISTENCEUTIL_H

#include "can/sessionviewconfig.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QStringList>

/// 工作区/会话历史 JSON 的公共编解码、版本头与备份命名工具。
class Persistence
{
    Q_DECLARE_TR_FUNCTIONS(Persistence)
public:
    enum class JsonReadStatus {
        Ok,
        NotFound,
        ReadError,
        ParseError
    };

    static QString appVersion();

    static int workspaceSchemaVersion();
    static int sessionManagerSchemaVersion();

    static JsonReadStatus readJsonObject(const QString &filePath,
                                         QJsonObject *root,
                                         QString *error = nullptr);
    static bool writeJsonObject(const QString &filePath,
                                const QJsonObject &root,
                                QString *error = nullptr);

    /// 校验 format / schemaVersion / createdByVersion 头字段。
    /// 不执行迁移；调用方在 schemaVersion < currentVersion 时执行迁移。
    static bool parseHeader(const QJsonObject &root,
                            const QString &expectedFormat,
                            int currentVersion,
                            int *schemaVersion,
                            QString *error = nullptr);

    /// 把视图配置编码为 JSON；dbcPathText 由调用方决定相对/绝对形式。
    static QJsonObject viewConfigToJson(const SessionViewConfig &config,
                                        const QString &dbcPathText);
    /// 解码视图配置；路径字符串原样写入 config->dbcPath，由调用方解析。
    static bool viewConfigFromJson(const QJsonObject &object,
                                   SessionViewConfig *config,
                                   QString *error = nullptr);

    /// 生成应用自己的备份文件：<原文件名>.backup-v<版本>-<yyyyMMdd-HHmmss>[-N].json
    static QString createBackup(const QString &filePath, QString *error = nullptr);
    static bool isBackupFileName(const QString &fileName,
                                 QString *originalFileName = nullptr);
};

#endif // PERSISTENCEUTIL_H
