#include "persistence/persistenceutil.h"
#include "persistence/sessionmanager.h"
#include "persistence/workspacefile.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTemporaryDir>

#include <cstdio>

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool ok, const char *what)
{
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "FAIL: %s\n", what);
    }
}

bool writeFile(const QString &path, const QByteArray &bytes)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    return file.write(bytes) == bytes.size();
}

QByteArray readAll(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QByteArray();
    return file.readAll();
}

QJsonObject readJson(const QString &path)
{
    return QJsonDocument::fromJson(readAll(path)).object();
}

SessionViewConfig makeConfig(const QString &id, const QString &title)
{
    SessionViewConfig config;
    config.viewId = id;
    config.viewTitle = title;
    config.endpoint.adapterType = 0;
    config.endpoint.channel = 0;
    config.endpoint.deviceId = QStringLiteral("PCAN_USBBUS1");
    config.params.baud = CanBaudRate::BR_500K;
    config.params.dataBaud = CanDataBaudRate::None;
    return config;
}

void testWorkspaceRoundTripAndPaths()
{
    QTemporaryDir temp;
    check(temp.isValid(), "temporary directory available");

    const QString workspaceDir = temp.filePath(QStringLiteral("workspace"));
    QDir().mkpath(workspaceDir + QStringLiteral("/dbc"));
    const QString insideDbc = workspaceDir + QStringLiteral("/dbc/engine.dbc");
    check(writeFile(insideDbc, QByteArray("VERSION \"\"\n")), "inside DBC fixture created");

    const QString externalDir = temp.filePath(QStringLiteral("external"));
    QDir().mkpath(externalDir);
    const QString outsideDbc = externalDir + QStringLiteral("/other.dbc");
    check(writeFile(outsideDbc, QByteArray("VERSION \"\"\n")), "outside DBC fixture created");

    SessionViewConfig first = makeConfig(QStringLiteral("view-1"),
                                         QStringLiteral("发动机视图"));
    first.endpoint.adapterType = 0;
    first.endpoint.channel = 0;
    first.endpoint.deviceId = QStringLiteral("PCAN_USBBUS1");
    first.params.baud = CanBaudRate::BR_250K;
    first.params.dataBaud = CanDataBaudRate::BR_2M;
    first.filter.passAll = false;
    first.filter.idText = QStringLiteral("123-FF0");
    first.filter.channelEnabled.insert(0, true);
    first.filter.channelEnabled.insert(1, false);
    first.autoScroll = false;
    first.dbcSplitterSizes = QList<int>{320, 200};
    first.dbcPath = insideDbc;

    SessionViewConfig second = makeConfig(QStringLiteral("view-2"),
                                          QStringLiteral("扩展帧视图"));
    second.endpoint.adapterType = 3;
    second.endpoint.channel = 5;
    second.endpoint.deviceId = QStringLiteral("ZCANFD_dev");
    second.params.baud = CanBaudRate::BR_1M;
    second.params.dataBaud = CanDataBaudRate::None;
    second.filter.passAll = true;
    second.filter.idText = QString();
    second.filter.channelEnabled.insert(3, false);
    second.autoScroll = true;
    second.dbcSplitterSizes = QList<int>{400, 180};
    second.dbcPath = outsideDbc;

    WorkspaceData data;
    data.dockStateXml = QStringLiteral("<DockState version=\"1\"><DockWidget Name=\"x\"/></DockState>");
    data.views << first << second;

    const QString workspacePath = workspaceDir + QStringLiteral("/my.qws.json");
    QString error;
    check(WorkspaceFile::save(workspacePath, data, &error), "workspace saves");

    const QJsonObject savedRoot = readJson(workspacePath);
    check(savedRoot.value(QStringLiteral("format")).toString() == WorkspaceFile::formatId(),
          "workspace format field written");
    check(savedRoot.value(QStringLiteral("schemaVersion")).toInt()
              == Persistence::workspaceSchemaVersion(),
          "workspace schemaVersion written");
    check(savedRoot.value(QStringLiteral("createdByVersion")).toString()
              == Persistence::appVersion(),
          "workspace createdByVersion written");
    check(savedRoot.value(QStringLiteral("dockStateXml")).toString() == data.dockStateXml,
          "workspace dock state written");
    const QJsonArray savedViews = savedRoot.value(QStringLiteral("views")).toArray();
    check(savedViews.size() == 2, "workspace writes both views");
    const QJsonObject savedFirst = savedViews.at(0).toObject();
    const QString storedFirstPath = savedFirst.value(QStringLiteral("dbcPath")).toString();
    check(!QDir::isAbsolutePath(storedFirstPath)
              && storedFirstPath.endsWith(QStringLiteral("dbc/engine.dbc")),
          "workspace-internal DBC stored as relative path");
    const QString storedSecondPath = savedViews.at(1).toObject()
                                         .value(QStringLiteral("dbcPath")).toString();
    check(QDir::isAbsolutePath(storedSecondPath)
              && storedSecondPath.endsWith(QStringLiteral("other.dbc")),
          "workspace-external DBC stored as absolute path");
    check(savedFirst.value(QStringLiteral("title")).toString() == first.viewTitle,
          "view title written");
    check(savedFirst.value(QStringLiteral("filter")).toObject()
              .value(QStringLiteral("passAll")).toBool() == false,
          "filter passAll written");
    check(savedFirst.value(QStringLiteral("filter")).toObject()
              .value(QStringLiteral("idText")).toString() == first.filter.idText,
          "filter idText written");
    check(savedFirst.value(QStringLiteral("filter")).toObject()
              .value(QStringLiteral("channels")).toObject()
              .value(QStringLiteral("1")).toBool() == false,
          "channel enable state written");
    check(savedFirst.value(QStringLiteral("connection")).toObject()
              .value(QStringLiteral("baud")).toString() == QStringLiteral("250K")
              && savedFirst.value(QStringLiteral("connection")).toObject()
                     .value(QStringLiteral("dataBaud")).toString() == QStringLiteral("2M"),
          "connection params written");
    check(savedFirst.value(QStringLiteral("endpoint")).toObject()
              .value(QStringLiteral("deviceId")).toString() == first.endpoint.deviceId,
          "endpoint identity written");

    const WorkspaceFile::LoadResult loaded = WorkspaceFile::load(workspacePath);
    check(loaded.status == WorkspaceFile::LoadStatus::Ok, "workspace loads");
    check(loaded.schemaVersion == Persistence::workspaceSchemaVersion()
              && !loaded.migrated,
          "workspace load reports current schema version");
    check(loaded.data.dockStateXml == data.dockStateXml, "dock state round-trips");
    check(loaded.data.views.size() == 2, "workspace loads both views");
    if (loaded.data.views.size() == 2) {
        const SessionViewConfig &a = loaded.data.views.at(0);
        const SessionViewConfig &b = loaded.data.views.at(1);
        check(a.viewId == first.viewId && a.viewTitle == first.viewTitle,
              "view id and title round-trip");
        check(a.endpoint == first.endpoint, "endpoint round-trips");
        check(a.params == first.params, "connection params round-trip");
        check(a.filter.passAll == first.filter.passAll
                  && a.filter.idText == first.filter.idText
                  && a.filter.channelEnabled.value(1, true) == false,
              "filter round-trips");
        check(a.autoScroll == first.autoScroll, "autoScroll round-trips");
        check(a.dbcSplitterSizes == first.dbcSplitterSizes, "splitter sizes round-trip");
        check(QDir::isAbsolutePath(a.dbcPath)
                  && QFileInfo(a.dbcPath).canonicalFilePath()
                         == QFileInfo(insideDbc).canonicalFilePath(),
              "internal DBC resolved back to absolute path");
        check(QDir::isAbsolutePath(b.dbcPath)
                  && QFileInfo(b.dbcPath).canonicalFilePath()
                         == QFileInfo(outsideDbc).canonicalFilePath(),
              "external DBC path round-trips");
    }

    // Saving over a compatible workspace does not create a backup.
    check(WorkspaceFile::save(workspacePath, data, &error),
          "compatible workspace can be overwritten");
    check(QDir(workspaceDir).entryList(QStringList{QStringLiteral("*.backup-*")},
                                       QDir::Files).isEmpty(),
          "no backup created for compatible overwrite");

    // Future schema / malformed / missing headers are incompatible and not modified.
    const QJsonObject futureRoot = [&]() {
        QJsonObject root;
        root.insert(QStringLiteral("format"), WorkspaceFile::formatId());
        root.insert(QStringLiteral("schemaVersion"),
                    Persistence::workspaceSchemaVersion() + 1);
        root.insert(QStringLiteral("createdByVersion"), Persistence::appVersion());
        root.insert(QStringLiteral("views"), QJsonArray());
        return root;
    }();
    const QString futurePath = workspaceDir + QStringLiteral("/future.json");
    check(writeFile(futurePath, QJsonDocument(futureRoot).toJson()),
          "future-schema workspace written");
    const QByteArray futureBytes = readAll(futurePath);
    WorkspaceFile::LoadResult result = WorkspaceFile::load(futurePath);
    check(result.status == WorkspaceFile::LoadStatus::Incompatible
              && !result.error.isEmpty(),
          "future workspace schema rejected");
    check(readAll(futurePath) == futureBytes, "incompatible workspace left unchanged");

    const QString malformedPath = workspaceDir + QStringLiteral("/malformed.json");
    check(writeFile(malformedPath, QByteArray("{ not valid json")),
          "malformed workspace written");
    result = WorkspaceFile::load(malformedPath);
    check(result.status == WorkspaceFile::LoadStatus::Incompatible,
          "malformed workspace rejected");

    const QString noVersionPath = workspaceDir + QStringLiteral("/no-version.json");
    QJsonObject noVersion = futureRoot;
    noVersion.insert(QStringLiteral("schemaVersion"), 1);
    noVersion.remove(QStringLiteral("createdByVersion"));
    check(writeFile(noVersionPath, QJsonDocument(noVersion).toJson()),
          "workspace without createdByVersion written");
    result = WorkspaceFile::load(noVersionPath);
    check(result.status == WorkspaceFile::LoadStatus::Incompatible,
          "workspace missing createdByVersion rejected");

    result = WorkspaceFile::load(workspaceDir + QStringLiteral("/missing.json"));
    check(result.status == WorkspaceFile::LoadStatus::NotFound,
          "missing workspace reported as not found");

    // Compatible backup search only considers app-generated backup names.
    const QString backupName = QStringLiteral("old.json.backup-v%1-20261229-150000.json")
                                   .arg(Persistence::appVersion());
    const QString compatibleBackupPath = workspaceDir + QLatin1Char('/') + backupName;
    check(writeFile(compatibleBackupPath, readAll(workspacePath)),
          "compatible workspace backup created");
    check(Persistence::isBackupFileName(backupName), "backup name recognized");
    QString originalName;
    check(Persistence::isBackupFileName(backupName, &originalName)
              && originalName == QStringLiteral("old.json"),
          "backup original filename extracted");
    check(!Persistence::isBackupFileName(QStringLiteral("workspace.json")),
          "normal json is not a backup name");
    const QStringList backups = WorkspaceFile::compatibleBackups(workspaceDir);
    check(backups.contains(QFileInfo(compatibleBackupPath).absoluteFilePath()),
          "compatible workspace backup found in same directory");
    check(!backups.contains(QFileInfo(futurePath).absoluteFilePath()),
          "non-backup workspace not offered as compatible backup");

    // Rebuilding over an incompatible file first creates a backup preserving its bytes.
    check(WorkspaceFile::save(futurePath, data, &error),
          "workspace save over incompatible file succeeds");
    const QStringList futureBackups = QDir(workspaceDir).entryList(
        QStringList{QStringLiteral("future.json.backup-v*.json")}, QDir::Files);
    check(futureBackups.size() == 1, "backup created before overwriting incompatible workspace");
    if (!futureBackups.isEmpty()) {
        const QString futureBackupPath = workspaceDir + QLatin1Char('/') + futureBackups.first();
        check(readAll(futureBackupPath) == futureBytes,
              "backup preserves incompatible workspace content");
        const QRegularExpression namePattern(
            QStringLiteral("^future\\.json\\.backup-v%1-\\d{8}-\\d{6}(-\\d+)?\\.json$")
                .arg(QRegularExpression::escape(Persistence::appVersion())));
        check(namePattern.match(futureBackups.first()).hasMatch(),
              "backup name includes original filename, version and timestamp");
        const QStringList compatibleAfter =
            WorkspaceFile::compatibleBackups(workspaceDir);
        check(!compatibleAfter.contains(QFileInfo(futureBackupPath).absoluteFilePath()),
              "incompatible backup is not offered as compatible");
    }
    const WorkspaceFile::LoadResult rebuilt = WorkspaceFile::load(futurePath);
    check(rebuilt.status == WorkspaceFile::LoadStatus::Ok
              && rebuilt.data.views.size() == 2,
          "rebuilt workspace is loadable");

    // Missing required nested fields are rejected by the view codec.
    QJsonObject brokenView = Persistence::viewConfigToJson(first, first.dbcPath);
    brokenView.remove(QStringLiteral("endpoint"));
    SessionViewConfig decoded;
    QString codecError;
    check(!Persistence::viewConfigFromJson(brokenView, &decoded, &codecError)
              && !codecError.isEmpty(),
          "view without endpoint rejected");
    brokenView = Persistence::viewConfigToJson(first, first.dbcPath);
    QJsonObject badConnection;
    badConnection.insert(QStringLiteral("baud"), QStringLiteral("bogus"));
    badConnection.insert(QStringLiteral("dataBaud"), QString());
    brokenView.insert(QStringLiteral("connection"), badConnection);
    check(!Persistence::viewConfigFromJson(brokenView, &decoded, &codecError),
          "unknown baud string rejected");
}

void testSessionManagerRecords()
{
    QTemporaryDir temp;
    check(temp.isValid(), "session manager temp directory available");

    const QString filePath = temp.filePath(QStringLiteral("config/session-manager.json"));
    SessionManager manager(filePath);
    SessionManager::LoadResult result = manager.load();
    check(result.status == SessionManager::LoadStatus::NotFound,
          "missing session history starts empty");
    check(manager.records().isEmpty(), "missing session history has no records");

    SessionViewConfig first = makeConfig(QStringLiteral("record-1"),
                                         QStringLiteral("视图 A"));
    first.dbcPath = temp.filePath(QStringLiteral("a.dbc"));
    first.filter.passAll = false;
    first.filter.idText = QStringLiteral("100-7F0");
    first.filter.channelEnabled.insert(0, false);
    const QDateTime time1 = QDateTime::fromString(QStringLiteral("2026-12-29T15:00:00"),
                                                 Qt::ISODate);
    QString error;
    check(manager.addOrUpdateRecord(first, time1, &error),
          "session record added and persisted");
    check(QFileInfo::exists(filePath), "session history file created");
    check(manager.records().size() == 1, "one record stored");

    const QJsonObject savedRoot = readJson(filePath);
    check(savedRoot.value(QStringLiteral("format")).toString()
              == QStringLiteral("QCanAnalyzer.SessionManager"),
          "session history format field written");
    check(savedRoot.value(QStringLiteral("schemaVersion")).toInt()
              == Persistence::sessionManagerSchemaVersion(),
          "session history schemaVersion written");
    check(savedRoot.value(QStringLiteral("createdByVersion")).toString()
              == Persistence::appVersion(),
          "session history createdByVersion written");
    const QJsonArray savedRecords = savedRoot.value(QStringLiteral("records")).toArray();
    check(savedRecords.size() == 1, "session history records array written");
    const QJsonObject savedRecord = savedRecords.at(0).toObject();
    check(savedRecord.value(QStringLiteral("id")).toString()
              == first.viewId,
          "record id written");
    check(savedRecord.value(QStringLiteral("lastOpened")).toString()
              == time1.toString(Qt::ISODate),
          "lastOpened written");
    check(QDir::isAbsolutePath(savedRecord.value(QStringLiteral("dbcPath")).toString()),
          "session history stores DBC path as absolute");
    check(savedRecord.value(QStringLiteral("filter")).toObject()
              .value(QStringLiteral("passAll")).toBool() == false,
          "session history filter written");

    SessionViewConfig second = makeConfig(QStringLiteral("record-2"),
                                          QStringLiteral("视图 B"));
    second.params.baud = CanBaudRate::BR_1M;
    second.params.dataBaud = CanDataBaudRate::BR_5M;
    const QDateTime time2 = time1.addSecs(60);
    check(manager.addOrUpdateRecord(second, time2, &error),
          "second session record added");
    check(manager.records().size() == 2, "two records stored");

    SessionViewConfig renamed = first;
    renamed.viewTitle = QStringLiteral("视图 A 修改");
    renamed.filter.idText = QStringLiteral("ABC");
    renamed.autoScroll = false;
    const QDateTime time3 = time1.addSecs(120);
    check(manager.addOrUpdateRecord(renamed, time3, &error),
          "existing session record updated");
    check(manager.records().size() == 2, "update does not duplicate record");

    SessionManager reloaded(filePath);
    result = reloaded.load();
    check(result.status == SessionManager::LoadStatus::Ok
              && !result.migrated && result.schemaVersion == 1,
          "session history reloads");
    check(reloaded.records().size() == 2, "reloaded history keeps two records");
    const SessionRecord *found = reloaded.findRecord(first.viewId);
    check(found != nullptr, "reloaded record found by id");
    if (found) {
        check(found->config.viewTitle == renamed.viewTitle,
              "updated title persisted");
        check(found->config.filter.idText == renamed.filter.idText
                  && found->config.filter.channelEnabled.value(0, true) == false,
              "updated filter persisted");
        check(found->config.endpoint == first.endpoint
                  && found->config.params == first.params,
              "endpoint and params persisted");
        check(found->config.dbcPath == QDir::cleanPath(first.dbcPath),
              "absolute DBC path persisted");
        check(found->lastOpened == time3, "lastOpened update persisted");
    }
    const SessionRecord *secondFound = reloaded.findRecord(second.viewId);
    check(secondFound && secondFound->config.params.dataBaud == CanDataBaudRate::BR_5M
              && secondFound->config.params.baud == CanBaudRate::BR_1M,
          "CAN-FD params persisted");

    SessionViewConfig closed = renamed;
    closed.viewTitle = QStringLiteral("关闭时标题");
    check(reloaded.updateRecordConfig(closed, &error),
          "record config updated on session close");
    const int countBeforeGhost = reloaded.records().size();
    check(reloaded.updateRecordConfig(makeConfig(QStringLiteral("ghost"), QStringLiteral("x")),
                                      &error),
          "updating unknown record is a no-op");
    check(reloaded.records().size() == countBeforeGhost
              && !reloaded.findRecord(QStringLiteral("ghost")),
          "unknown record is not resurrected");

    SessionManager reloadedAgain(filePath);
    check(reloadedAgain.load().status == SessionManager::LoadStatus::Ok,
          "history reloads after close update");
    const SessionRecord *closedRecord = reloadedAgain.findRecord(first.viewId);
    check(closedRecord && closedRecord->config.viewTitle == closed.viewTitle,
          "close-time config persisted");

    check(reloadedAgain.removeRecord(second.viewId, &error),
          "record removed");
    check(reloadedAgain.records().size() == 1
              && !reloadedAgain.findRecord(second.viewId),
          "removed record gone from memory");
    SessionManager afterRemove(filePath);
    check(afterRemove.load().status == SessionManager::LoadStatus::Ok
              && afterRemove.records().size() == 1,
          "removed record gone from disk");

    // Disabled persistence keeps records in memory but does not create/write the file.
    const QString disabledPath = temp.filePath(QStringLiteral("disabled/session-manager.json"));
    SessionManager disabled(disabledPath);
    disabled.setPersistenceEnabled(false);
    check(disabled.addOrUpdateRecord(makeConfig(QStringLiteral("disabled-1"),
                                                QStringLiteral("Disabled")),
                                     time1, &error),
          "disabled manager accepts in-memory record");
    check(!QFileInfo::exists(disabledPath), "disabled manager does not write file");
}

void testSessionManagerCompatibilityBackups()
{
    QTemporaryDir temp;
    check(temp.isValid(), "compat temp directory available");

    const QString configDir = temp.filePath(QStringLiteral("config"));
    const QString filePath = configDir + QStringLiteral("/session-manager.json");
    SessionManager base(filePath);
    SessionViewConfig config = makeConfig(QStringLiteral("kept-1"),
                                          QStringLiteral("保留记录"));
    config.dbcPath = temp.filePath(QStringLiteral("kept.dbc"));
    const QDateTime opened = QDateTime::fromString(QStringLiteral("2026-12-29T16:00:00"),
                                                   Qt::ISODate);
    QString error;
    check(base.addOrUpdateRecord(config, opened, &error), "base history created");
    const QByteArray validBytes = readAll(filePath);

    QJsonObject futureRoot = readJson(filePath);
    futureRoot.insert(QStringLiteral("schemaVersion"),
                      Persistence::sessionManagerSchemaVersion() + 1);
    check(writeFile(filePath, QJsonDocument(futureRoot).toJson()),
          "future session history written");
    const QByteArray futureBytes = readAll(filePath);

    const QString compatibleBackupPath = configDir
        + QStringLiteral("/session-manager.json.backup-v%1-20261229-150000.json")
              .arg(Persistence::appVersion());
    check(writeFile(compatibleBackupPath, validBytes),
          "compatible session history backup written");

    SessionManager conflict(filePath);
    SessionManager::LoadResult result = conflict.load();
    check(result.status == SessionManager::LoadStatus::Incompatible
              && !result.error.isEmpty(),
          "future session history rejected");
    check(conflict.records().isEmpty(), "incompatible load leaves records empty");
    check(readAll(filePath) == futureBytes, "incompatible load does not modify file");

    const QStringList backups = conflict.compatibleBackups();
    check(backups.contains(QFileInfo(compatibleBackupPath).absoluteFilePath()),
          "compatible session history backup found");
    check(!backups.contains(QFileInfo(filePath).absoluteFilePath()),
          "main history file is not listed as backup");

    check(conflict.restoreFromBackup(compatibleBackupPath, &error),
          "restore session history from backup succeeds");
    check(conflict.records().size() == 1
              && conflict.findRecord(config.viewId) != nullptr,
          "restored history contains backup records");
    SessionManager restored(filePath);
    check(restored.load().status == SessionManager::LoadStatus::Ok
              && restored.records().size() == 1,
          "restored history is written to main file");

    QString futureBackupPath;
    const QStringList allBackups = QDir(configDir).entryList(
        QStringList{QStringLiteral("session-manager.json.backup-v*.json")}, QDir::Files);
    for (const QString &entry : allBackups) {
        const QString fullPath = configDir + QLatin1Char('/') + entry;
        if (readAll(fullPath) == futureBytes) {
            futureBackupPath = fullPath;
            break;
        }
    }
    check(!futureBackupPath.isEmpty(),
          "restore backs up incompatible main history first");
    check(!conflict.compatibleBackups().contains(futureBackupPath),
          "incompatible history backup not offered as compatible");

    // backupAndReset backs up a malformed file and creates an empty valid history.
    check(writeFile(filePath, QByteArray("{broken")), "malformed history written");
    const QByteArray brokenBytes = readAll(filePath);
    SessionManager resetter(filePath);
    check(resetter.load().status == SessionManager::LoadStatus::Incompatible,
          "malformed history rejected");
    check(readAll(filePath) == brokenBytes, "malformed history not modified by load");
    QString backupPath;
    check(resetter.backupAndReset(&backupPath, &error),
          "backupAndReset succeeds");
    check(!backupPath.isEmpty() && QFileInfo::exists(backupPath)
              && readAll(backupPath) == brokenBytes,
          "backupAndReset preserves original file bytes");
    SessionManager afterReset(filePath);
    check(afterReset.load().status == SessionManager::LoadStatus::Ok
              && afterReset.records().isEmpty(),
          "backupAndReset creates empty valid history");
}

void testJsonReadHelpers()
{
    QTemporaryDir temp;
    check(temp.isValid(), "json helper temp directory available");

    QJsonObject root;
    QString error;
    const Persistence::JsonReadStatus missing = Persistence::readJsonObject(
        temp.filePath(QStringLiteral("missing.json")), &root, &error);
    check(missing == Persistence::JsonReadStatus::NotFound, "missing JSON reported");

    const QString arrayPath = temp.filePath(QStringLiteral("array.json"));
    check(writeFile(arrayPath, QByteArray("[1, 2, 3]")), "array json written");
    error.clear();
    const Persistence::JsonReadStatus arrayStatus = Persistence::readJsonObject(
        arrayPath, &root, &error);
    check(arrayStatus == Persistence::JsonReadStatus::ParseError
              && !error.isEmpty(),
          "non-object JSON rejected");

    const QString badPath = temp.filePath(QStringLiteral("bad.json"));
    check(writeFile(badPath, QByteArray("{broken")), "broken json written");
    error.clear();
    const Persistence::JsonReadStatus badStatus = Persistence::readJsonObject(
        badPath, &root, &error);
    check(badStatus == Persistence::JsonReadStatus::ParseError && !error.isEmpty(),
          "malformed JSON reported");
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("QCanAnalyzer"));
    app.setApplicationName(QStringLiteral("QCanAnalyzer"));

    testWorkspaceRoundTripAndPaths();
    testSessionManagerRecords();
    testSessionManagerCompatibilityBackups();
    testJsonReadHelpers();

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
