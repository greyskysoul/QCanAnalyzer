#include "persistence/workspacefile.h"
#include "persistence/persistenceutil.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>

#include <algorithm>

namespace {

bool isInsideRelative(const QString &relativePath)
{
    if (relativePath.isEmpty() || QDir::isAbsolutePath(relativePath))
        return false;
    if (relativePath == QLatin1String(".."))
        return false;
    return !relativePath.startsWith(QLatin1String("../"))
        && !relativePath.startsWith(QLatin1String("..\\"));
}

bool migrateWorkspace(QJsonObject &root, int fromVersion, int toVersion, QString *error)
{
    Q_UNUSED(root);
    int version = fromVersion;
    while (version < toVersion) {
        // 当前唯一结构版本为 1。以后新增 schemaVersion 时，在此按版本逐级转换。
        if (error) {
            *error = WorkspaceFile::tr("不支持从 schemaVersion %1 迁移到 %2")
                         .arg(version)
                         .arg(toVersion);
        }
        return false;
    }
    return true;
}

QString storedDbcPath(const QString &dbcPath, const QString &workspaceDirectory)
{
    if (dbcPath.isEmpty())
        return QString();

    const QString absolute = QDir::cleanPath(
        QDir::isAbsolutePath(dbcPath)
            ? dbcPath
            : QDir(workspaceDirectory).absoluteFilePath(dbcPath));

    const QString canonicalDir = QDir(workspaceDirectory).canonicalPath();
    const QString canonicalFile = QFileInfo(absolute).canonicalFilePath();
    if (!canonicalDir.isEmpty() && !canonicalFile.isEmpty()) {
        const QString relative = QDir(canonicalDir).relativeFilePath(canonicalFile);
        if (isInsideRelative(relative))
            return QDir::fromNativeSeparators(relative);
        return QDir::fromNativeSeparators(absolute);
    }

    const QString relative = QDir(workspaceDirectory).relativeFilePath(absolute);
    if (isInsideRelative(relative))
        return QDir::fromNativeSeparators(relative);
    return QDir::fromNativeSeparators(absolute);
}

} // namespace

QString WorkspaceFile::formatId()
{
    return QStringLiteral("QCanAnalyzer.Workspace");
}

WorkspaceFile::LoadResult WorkspaceFile::load(const QString &filePath)
{
    LoadResult result;
    QJsonObject root;
    QString error;

    const Persistence::JsonReadStatus readStatus =
        Persistence::readJsonObject(filePath, &root, &error);
    if (readStatus == Persistence::JsonReadStatus::NotFound) {
        result.status = LoadStatus::NotFound;
        result.error = error;
        return result;
    }
    if (readStatus == Persistence::JsonReadStatus::ReadError) {
        result.status = LoadStatus::ReadError;
        result.error = error;
        return result;
    }
    if (readStatus == Persistence::JsonReadStatus::ParseError) {
        result.status = LoadStatus::Incompatible;
        result.error = error;
        return result;
    }

    int version = 0;
    if (!Persistence::parseHeader(root, formatId(),
                                  Persistence::workspaceSchemaVersion(),
                                  &version, &error)) {
        result.status = LoadStatus::Incompatible;
        result.error = error;
        return result;
    }
    const bool needsMigration =
        version < Persistence::workspaceSchemaVersion();
    if (needsMigration
        && !migrateWorkspace(root, version,
                             Persistence::workspaceSchemaVersion(), &error)) {
        result.status = LoadStatus::Incompatible;
        result.error = error;
        return result;
    }

    const QJsonValue viewsValue = root.value(QStringLiteral("views"));
    if (!viewsValue.isArray()) {
        result.status = LoadStatus::Incompatible;
        result.error = tr("工作区缺少 views 数组");
        return result;
    }

    const QString workspaceDirectory = QFileInfo(filePath).absolutePath();
    WorkspaceData data;
    data.dockStateXml = root.value(QStringLiteral("dockStateXml")).toString();

    const QJsonArray views = viewsValue.toArray();
    for (int i = 0; i < views.size(); ++i) {
        if (!views.at(i).isObject()) {
            result.status = LoadStatus::Incompatible;
            result.error = tr("工作区第 %1 个视图不是对象").arg(i + 1);
            return result;
        }
        SessionViewConfig config;
        QString viewError;
        if (!Persistence::viewConfigFromJson(views.at(i).toObject(),
                                             &config, &viewError)) {
            result.status = LoadStatus::Incompatible;
            result.error = tr("工作区第 %1 个视图配置无效：%2")
                               .arg(i + 1)
                               .arg(viewError);
            return result;
        }
        if (!config.dbcPath.isEmpty()) {
            config.dbcPath = QDir::cleanPath(
                QDir::isAbsolutePath(config.dbcPath)
                    ? config.dbcPath
                    : QDir(workspaceDirectory).absoluteFilePath(config.dbcPath));
        }
        data.views.append(config);
    }

    result.status = LoadStatus::Ok;
    result.data = data;
    result.schemaVersion = version;
    result.migrated = needsMigration;
    return result;
}

bool WorkspaceFile::save(const QString &filePath, const WorkspaceData &data,
                         QString *error)
{
    const QFileInfo target(filePath);
    if (target.exists()) {
        const LoadResult existing = load(target.absoluteFilePath());
        if (existing.status == LoadStatus::Incompatible) {
            QString backupError;
            const QString backup =
                Persistence::createBackup(target.absoluteFilePath(), &backupError);
            if (backup.isEmpty()) {
                if (error)
                    *error = backupError;
                return false;
            }
        } else if (existing.status == LoadStatus::ReadError) {
            if (error)
                *error = existing.error;
            return false;
        }
    }

    QJsonObject root;
    root.insert(QStringLiteral("format"), formatId());
    root.insert(QStringLiteral("schemaVersion"),
                Persistence::workspaceSchemaVersion());
    root.insert(QStringLiteral("createdByVersion"), Persistence::appVersion());
    root.insert(QStringLiteral("savedAt"),
                QDateTime::currentDateTime().toString(Qt::ISODate));
    root.insert(QStringLiteral("dockStateXml"), data.dockStateXml);

    const QString workspaceDirectory = target.absolutePath();
    QJsonArray views;
    for (const SessionViewConfig &config : data.views) {
        const QString path =
            storedDbcPath(config.dbcPath, workspaceDirectory);
        views.append(Persistence::viewConfigToJson(config, path));
    }
    root.insert(QStringLiteral("views"), views);

    return Persistence::writeJsonObject(target.absoluteFilePath(), root, error);
}

QStringList WorkspaceFile::compatibleBackups(const QString &directoryPath)
{
    QDir directory(directoryPath);
    if (!directory.exists())
        return QStringList();

    const QStringList entries = directory.entryList(
        QStringList{QStringLiteral("*.json")},
        QDir::Files | QDir::Readable);
    QStringList backups;
    for (const QString &entry : entries) {
        if (!Persistence::isBackupFileName(entry))
            continue;
        const QString fullPath = directory.absoluteFilePath(entry);
        if (load(fullPath).status == LoadStatus::Ok)
            backups.append(fullPath);
    }
    std::sort(backups.begin(), backups.end(), [](const QString &a, const QString &b) {
        const QDateTime aTime = QFileInfo(a).lastModified();
        const QDateTime bTime = QFileInfo(b).lastModified();
        if (aTime != bTime)
            return aTime > bTime;
        return QString::localeAwareCompare(a, b) < 0;
    });
    return backups;
}
