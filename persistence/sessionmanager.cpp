#include "persistence/sessionmanager.h"
#include "persistence/persistenceutil.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonValue>
#include <QSet>
#include <QStandardPaths>
#include <QUuid>

#include <algorithm>

namespace {

QString sessionFormatId()
{
    return QStringLiteral("QCanAnalyzer.SessionManager");
}

bool migrateSessionManager(QJsonObject &root, int fromVersion, int toVersion,
                           QString *error)
{
    Q_UNUSED(root);
    int version = fromVersion;
    while (version < toVersion) {
        // 当前唯一结构版本为 1。以后新增 schemaVersion 时，在此按版本逐级转换。
        if (error) {
            *error = SessionManager::tr("不支持从 schemaVersion %1 迁移到 %2")
                         .arg(version)
                         .arg(toVersion);
        }
        return false;
    }
    return true;
}

QDateTime parseTimestamp(const QJsonValue &value)
{
    const QString text = value.toString();
    if (text.isEmpty())
        return QDateTime();
    QDateTime time = QDateTime::fromString(text, Qt::ISODateWithMs);
    if (!time.isValid())
        time = QDateTime::fromString(text, Qt::ISODate);
    return time;
}

} // namespace

SessionManager::SessionManager(const QString &filePath)
    : m_filePath(filePath.trimmed().isEmpty() ? defaultFilePath()
                                              : QFileInfo(filePath).absoluteFilePath())
{
}

QString SessionManager::defaultFilePath()
{
    QString directory = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (directory.isEmpty())
        directory = QDir::homePath() + QStringLiteral("/.qcananalyzer");
    return QDir(directory).filePath(QStringLiteral("session-manager.json"));
}

void SessionManager::setFilePath(const QString &filePath)
{
    if (filePath.trimmed().isEmpty())
        return;
    m_filePath = QFileInfo(filePath).absoluteFilePath();
}

SessionManager::LoadResult SessionManager::load()
{
    LoadResult result;
    m_records.clear();

    QJsonObject root;
    QString error;
    const Persistence::JsonReadStatus readStatus =
        Persistence::readJsonObject(m_filePath, &root, &error);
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
    if (!Persistence::parseHeader(root, sessionFormatId(),
                                  Persistence::sessionManagerSchemaVersion(),
                                  &version, &error)) {
        result.status = LoadStatus::Incompatible;
        result.error = error;
        return result;
    }
    const bool needsMigration =
        version < Persistence::sessionManagerSchemaVersion();
    if (needsMigration
        && !migrateSessionManager(root, version,
                                  Persistence::sessionManagerSchemaVersion(),
                                  &error)) {
        result.status = LoadStatus::Incompatible;
        result.error = error;
        return result;
    }

    const QJsonValue recordsValue = root.value(QStringLiteral("records"));
    if (!recordsValue.isArray()) {
        result.status = LoadStatus::Incompatible;
        result.error = tr("会话历史缺少 records 数组");
        return result;
    }

    QVector<SessionRecord> records;
    QSet<QString> usedIds;
    const QJsonArray array = recordsValue.toArray();
    for (int i = 0; i < array.size(); ++i) {
        if (!array.at(i).isObject()) {
            result.status = LoadStatus::Incompatible;
            result.error = tr("会话历史第 %1 条记录不是对象").arg(i + 1);
            return result;
        }
        const QJsonObject object = array.at(i).toObject();
        SessionViewConfig config;
        QString recordError;
        if (!Persistence::viewConfigFromJson(object, &config, &recordError)) {
            result.status = LoadStatus::Incompatible;
            result.error = tr("会话历史第 %1 条记录无效：%2")
                               .arg(i + 1)
                               .arg(recordError);
            return result;
        }

        SessionRecord record;
        record.id = object.value(QStringLiteral("id")).toString().trimmed();
        if (record.id.isEmpty())
            record.id = config.viewId;
        if (record.id.isEmpty() || usedIds.contains(record.id))
            record.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        usedIds.insert(record.id);
        config.viewId = record.id;
        record.config = config;
        record.lastOpened = parseTimestamp(object.value(QStringLiteral("lastOpened")));
        records.append(record);
    }

    m_records = records;
    result.status = LoadStatus::Ok;
    result.schemaVersion = version;
    result.migrated = needsMigration;
    return result;
}

QJsonObject SessionManager::serialize() const
{
    QJsonObject root;
    root.insert(QStringLiteral("format"), sessionFormatId());
    root.insert(QStringLiteral("schemaVersion"),
                Persistence::sessionManagerSchemaVersion());
    root.insert(QStringLiteral("createdByVersion"), Persistence::appVersion());
    root.insert(QStringLiteral("savedAt"),
                QDateTime::currentDateTime().toString(Qt::ISODate));

    QJsonArray records;
    for (const SessionRecord &record : m_records) {
        SessionViewConfig config = record.config;
        config.viewId = record.id;
        QString dbcPath;
        if (!config.dbcPath.isEmpty()) {
            dbcPath = QDir::cleanPath(
                QDir::isAbsolutePath(config.dbcPath)
                    ? config.dbcPath
                    : QDir::current().absoluteFilePath(config.dbcPath));
        }
        QJsonObject object =
            Persistence::viewConfigToJson(config, dbcPath);
        object.insert(QStringLiteral("id"), record.id);
        object.insert(QStringLiteral("lastOpened"),
                      record.lastOpened.toString(Qt::ISODate));
        records.append(object);
    }
    root.insert(QStringLiteral("records"), records);
    return root;
}

bool SessionManager::save(QString *error) const
{
    if (!m_persistenceEnabled)
        return true;
    return Persistence::writeJsonObject(m_filePath, serialize(), error);
}

QStringList SessionManager::compatibleBackups() const
{
    const QFileInfo info(m_filePath);
    QDir directory(info.absolutePath());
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
        SessionManager candidate(fullPath);
        if (candidate.load().status == LoadStatus::Ok)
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

bool SessionManager::restoreFromBackup(const QString &backupPath, QString *error)
{
    SessionManager loader(backupPath);
    const LoadResult result = loader.load();
    if (result.status != LoadStatus::Ok) {
        if (error) {
            *error = result.status == LoadStatus::NotFound
                ? tr("备份文件不存在：%1").arg(backupPath)
                : result.error;
        }
        return false;
    }

    if (QFileInfo::exists(m_filePath)) {
        QString backupError;
        const QString oldBackup = Persistence::createBackup(m_filePath, &backupError);
        if (oldBackup.isEmpty()) {
            if (error)
                *error = backupError;
            return false;
        }
    }

    m_records = loader.records();
    m_persistenceEnabled = true;
    return save(error);
}

bool SessionManager::backupAndReset(QString *backupPath, QString *error)
{
    if (backupPath)
        backupPath->clear();
    if (QFileInfo::exists(m_filePath)) {
        QString backupError;
        const QString backup = Persistence::createBackup(m_filePath, &backupError);
        if (backup.isEmpty()) {
            if (error)
                *error = backupError;
            return false;
        }
        if (backupPath)
            *backupPath = backup;
    }
    m_records.clear();
    m_persistenceEnabled = true;
    return save(error);
}

const SessionRecord *SessionManager::findRecord(const QString &id) const
{
    for (const SessionRecord &record : m_records) {
        if (record.id == id)
            return &record;
    }
    return nullptr;
}

bool SessionManager::addOrUpdateRecord(const SessionViewConfig &config,
                                       const QDateTime &lastOpened, QString *error)
{
    if (config.viewId.trimmed().isEmpty()) {
        if (error)
            *error = tr("会话配置缺少 viewId");
        return false;
    }

    SessionViewConfig stored = config;
    stored.viewId = config.viewId.trimmed();
    const QDateTime timestamp = lastOpened.isValid()
        ? lastOpened : QDateTime::currentDateTime();

    for (SessionRecord &record : m_records) {
        if (record.id == stored.viewId) {
            record.config = stored;
            record.lastOpened = timestamp;
            return save(error);
        }
    }

    SessionRecord record;
    record.id = stored.viewId;
    record.config = stored;
    record.lastOpened = timestamp;
    m_records.append(record);
    return save(error);
}

bool SessionManager::updateRecordConfig(const SessionViewConfig &config, QString *error)
{
    for (SessionRecord &record : m_records) {
        if (record.id == config.viewId) {
            SessionViewConfig stored = config;
            stored.viewId = record.id;
            record.config = stored;
            return save(error);
        }
    }
    return true;
}

bool SessionManager::removeRecord(const QString &id, QString *error)
{
    for (int i = 0; i < m_records.size(); ++i) {
        if (m_records.at(i).id == id) {
            m_records.removeAt(i);
            return save(error);
        }
    }
    return true;
}
