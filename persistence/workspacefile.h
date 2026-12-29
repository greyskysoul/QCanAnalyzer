#ifndef WORKSPACEFILE_H
#define WORKSPACEFILE_H

#include "can/sessionviewconfig.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QString>
#include <QStringList>
#include <QVector>

struct WorkspaceData {
    QString dockStateXml;
    QVector<SessionViewConfig> views;
};

/// 工作区 JSON 文件的读写、版本兼容与备份搜索。
class WorkspaceFile
{
    Q_DECLARE_TR_FUNCTIONS(WorkspaceFile)
public:
    enum class LoadStatus {
        Ok,
        NotFound,
        Incompatible,
        ReadError
    };

    struct LoadResult {
        LoadStatus status = LoadStatus::NotFound;
        WorkspaceData data;
        QString error;
        int schemaVersion = 0;
        bool migrated = false;
    };

    static QString formatId();

    static LoadResult load(const QString &filePath);

    /// 保存工作区。若目标文件存在但无法转换，先备份原文件再覆盖。
    static bool save(const QString &filePath, const WorkspaceData &data,
                     QString *error = nullptr);

    /// 在指定目录查找本应用生成且当前版本可加载的工作区备份。
    static QStringList compatibleBackups(const QString &directoryPath);
};

#endif // WORKSPACEFILE_H
