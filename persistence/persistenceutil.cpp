#include "persistence/persistenceutil.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QRegularExpression>
#include <QSaveFile>
#include <QUuid>

namespace {

constexpr int kWorkspaceSchemaVersion = 1;
constexpr int kSessionManagerSchemaVersion = 1;

bool intFromJson(const QJsonValue &value, int *out)
{
    if (!value.isDouble())
        return false;
    const double number = value.toDouble();
    const int integer = static_cast<int>(number);
    if (static_cast<double>(integer) != number)
        return false;
    *out = integer;
    return true;
}

bool parseBaudRateStrict(const QString &text, CanBaudRate *out)
{
    static const CanBaudRate values[] = {
        CanBaudRate::BR_1M, CanBaudRate::BR_800K, CanBaudRate::BR_500K,
        CanBaudRate::BR_250K, CanBaudRate::BR_125K, CanBaudRate::BR_100K,
        CanBaudRate::BR_50K, CanBaudRate::BR_20K, CanBaudRate::BR_10K,
        CanBaudRate::BR_5K
    };
    for (CanBaudRate value : values) {
        if (baudRateString(value) == text) {
            *out = value;
            return true;
        }
    }
    return false;
}

bool parseDataBaudRateStrict(const QString &text, CanDataBaudRate *out)
{
    if (text.isEmpty()) {
        *out = CanDataBaudRate::None;
        return true;
    }
    static const CanDataBaudRate values[] = {
        CanDataBaudRate::BR_500K, CanDataBaudRate::BR_1M,
        CanDataBaudRate::BR_2M, CanDataBaudRate::BR_4M,
        CanDataBaudRate::BR_5M, CanDataBaudRate::BR_8M,
        CanDataBaudRate::BR_10M
    };
    for (CanDataBaudRate value : values) {
        if (dataBaudRateString(value) == text) {
            *out = value;
            return true;
        }
    }
    return false;
}

} // namespace

QString Persistence::appVersion()
{
#ifdef APP_VERSION
    return QStringLiteral(APP_VERSION);
#else
    const QString version = QCoreApplication::applicationVersion();
    return version.isEmpty() ? QStringLiteral("0.0.0") : version;
#endif
}

int Persistence::workspaceSchemaVersion()
{
    return kWorkspaceSchemaVersion;
}

int Persistence::sessionManagerSchemaVersion()
{
    return kSessionManagerSchemaVersion;
}

Persistence::JsonReadStatus Persistence::readJsonObject(const QString &filePath,
                                                        QJsonObject *root,
                                                        QString *error)
{
    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        if (error)
            *error = tr("文件不存在：%1").arg(filePath);
        return JsonReadStatus::NotFound;
    }

    QFile file(info.absoluteFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = tr("无法读取文件：%1（%2）").arg(filePath, file.errorString());
        return JsonReadStatus::ReadError;
    }
    const QByteArray bytes = file.readAll();
    file.close();

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        if (error) {
            *error = tr("JSON 解析失败：%1（偏移 %2）")
                         .arg(parseError.errorString())
                         .arg(parseError.offset);
        }
        return JsonReadStatus::ParseError;
    }
    if (!document.isObject()) {
        if (error)
            *error = tr("JSON 根节点不是对象");
        return JsonReadStatus::ParseError;
    }
    if (root)
        *root = document.object();
    return JsonReadStatus::Ok;
}

bool Persistence::writeJsonObject(const QString &filePath, const QJsonObject &root,
                                  QString *error)
{
    const QFileInfo info(filePath);
    if (!QDir().mkpath(info.absolutePath())) {
        if (error)
            *error = tr("无法创建目录：%1").arg(info.absolutePath());
        return false;
    }

    QSaveFile file(info.absoluteFilePath());
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = tr("无法写入文件：%1（%2）").arg(filePath, file.errorString());
        return false;
    }
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size() || !file.commit()) {
        if (error)
            *error = tr("写入文件失败：%1（%2）").arg(filePath, file.errorString());
        return false;
    }
    return true;
}

bool Persistence::parseHeader(const QJsonObject &root, const QString &expectedFormat,
                              int currentVersion, int *schemaVersion, QString *error)
{
    const QString format = root.value(QStringLiteral("format")).toString();
    if (format != expectedFormat) {
        if (error)
            *error = tr("文件格式不匹配：期望 %1，实际 %2")
                         .arg(expectedFormat,
                              format.isEmpty() ? tr("(缺失)") : format);
        return false;
    }

    int version = 0;
    if (!intFromJson(root.value(QStringLiteral("schemaVersion")), &version)
        || version < 1) {
        if (error)
            *error = tr("缺少有效的 schemaVersion");
        return false;
    }
    if (version > currentVersion) {
        if (error) {
            *error = tr("文件由更新版本创建（schemaVersion %1，当前支持 %2）")
                         .arg(version)
                         .arg(currentVersion);
        }
        return false;
    }

    const QString createdBy = root.value(QStringLiteral("createdByVersion")).toString();
    if (createdBy.trimmed().isEmpty()) {
        if (error)
            *error = tr("缺少 createdByVersion");
        return false;
    }

    if (schemaVersion)
        *schemaVersion = version;
    return true;
}

QJsonObject Persistence::viewConfigToJson(const SessionViewConfig &config,
                                          const QString &dbcPathText)
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), config.viewId);
    object.insert(QStringLiteral("title"), config.viewTitle);

    QJsonObject endpoint;
    endpoint.insert(QStringLiteral("adapterType"), config.endpoint.adapterType);
    endpoint.insert(QStringLiteral("channel"), config.endpoint.channel);
    endpoint.insert(QStringLiteral("deviceId"), config.endpoint.deviceId);
    object.insert(QStringLiteral("endpoint"), endpoint);

    QJsonObject connection;
    connection.insert(QStringLiteral("baud"), baudRateString(config.params.baud));
    connection.insert(QStringLiteral("dataBaud"), dataBaudRateString(config.params.dataBaud));
    object.insert(QStringLiteral("connection"), connection);

    QJsonObject filter;
    filter.insert(QStringLiteral("passAll"), config.filter.passAll);
    filter.insert(QStringLiteral("idText"), config.filter.idText);
    QJsonObject channels;
    for (auto it = config.filter.channelEnabled.cbegin();
         it != config.filter.channelEnabled.cend(); ++it) {
        channels.insert(QString::number(it.key()), it.value());
    }
    filter.insert(QStringLiteral("channels"), channels);
    object.insert(QStringLiteral("filter"), filter);

    object.insert(QStringLiteral("dbcPath"), QDir::fromNativeSeparators(dbcPathText));
    object.insert(QStringLiteral("autoScroll"), config.autoScroll);
    QJsonArray splitter;
    for (int size : config.dbcSplitterSizes)
        splitter.append(size);
    object.insert(QStringLiteral("dbcSplitter"), splitter);
    return object;
}

bool Persistence::viewConfigFromJson(const QJsonObject &object,
                                     SessionViewConfig *config, QString *error)
{
    if (config)
        *config = SessionViewConfig();
    if (!config) {
        if (error)
            *error = tr("内部错误：视图配置输出为空");
        return false;
    }

    SessionViewConfig parsed;
    parsed.viewId = object.value(QStringLiteral("id")).toString().trimmed();
    if (parsed.viewId.isEmpty())
        parsed.viewId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    parsed.viewTitle = object.value(QStringLiteral("title")).toString();

    const QJsonValue endpointValue = object.value(QStringLiteral("endpoint"));
    if (!endpointValue.isObject()) {
        if (error)
            *error = tr("缺少 endpoint 对象");
        return false;
    }
    const QJsonObject endpoint = endpointValue.toObject();
    int adapterType = 0;
    int channel = 0;
    if (!intFromJson(endpoint.value(QStringLiteral("adapterType")), &adapterType)
        || !intFromJson(endpoint.value(QStringLiteral("channel")), &channel)
        || adapterType < 0 || channel < 0) {
        if (error)
            *error = tr("endpoint 的 adapterType/channel 无效");
        return false;
    }
    parsed.endpoint.adapterType = adapterType;
    parsed.endpoint.channel = channel;
    parsed.endpoint.deviceId = endpoint.value(QStringLiteral("deviceId")).toString();

    const QJsonValue connectionValue = object.value(QStringLiteral("connection"));
    if (!connectionValue.isObject()) {
        if (error)
            *error = tr("缺少 connection 对象");
        return false;
    }
    const QJsonObject connection = connectionValue.toObject();
    CanBaudRate baud = CanBaudRate::BR_500K;
    CanDataBaudRate dataBaud = CanDataBaudRate::None;
    if (!parseBaudRateStrict(connection.value(QStringLiteral("baud")).toString(), &baud)) {
        if (error)
            *error = tr("无法识别的仲裁域波特率：%1")
                         .arg(connection.value(QStringLiteral("baud")).toString());
        return false;
    }
    if (!parseDataBaudRateStrict(connection.value(QStringLiteral("dataBaud")).toString(),
                                 &dataBaud)) {
        if (error)
            *error = tr("无法识别的数据域波特率：%1")
                         .arg(connection.value(QStringLiteral("dataBaud")).toString());
        return false;
    }
    parsed.params.baud = baud;
    parsed.params.dataBaud = dataBaud;

    const QJsonValue filterValue = object.value(QStringLiteral("filter"));
    if (filterValue.isObject()) {
        const QJsonObject filter = filterValue.toObject();
        const QJsonValue passValue = filter.value(QStringLiteral("passAll"));
        if (passValue.isBool())
            parsed.filter.passAll = passValue.toBool();
        parsed.filter.idText = filter.value(QStringLiteral("idText")).toString();
        const QJsonValue channelsValue = filter.value(QStringLiteral("channels"));
        if (channelsValue.isObject()) {
            const QJsonObject channels = channelsValue.toObject();
            for (auto it = channels.constBegin(); it != channels.constEnd(); ++it) {
                bool okKey = false;
                const int channelKey = it.key().toInt(&okKey);
                if (okKey && it.value().isBool())
                    parsed.filter.channelEnabled.insert(channelKey, it.value().toBool());
            }
        }
    }

    parsed.dbcPath = object.value(QStringLiteral("dbcPath")).toString();
    const QJsonValue autoScrollValue = object.value(QStringLiteral("autoScroll"));
    if (autoScrollValue.isBool())
        parsed.autoScroll = autoScrollValue.toBool();

    const QJsonValue splitterValue = object.value(QStringLiteral("dbcSplitter"));
    if (splitterValue.isArray()) {
        const QJsonArray array = splitterValue.toArray();
        QList<int> sizes;
        for (const QJsonValue &value : array) {
            int size = 0;
            if (intFromJson(value, &size) && size >= 0)
                sizes.append(size);
        }
        if (sizes.size() >= 2)
            parsed.dbcSplitterSizes = sizes;
    }

    *config = parsed;
    return true;
}

QString Persistence::createBackup(const QString &filePath, QString *error)
{
    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        if (error)
            *error = tr("要备份的文件不存在：%1").arg(filePath);
        return QString();
    }

    const QString stamp = QDateTime::currentDateTime().toString(
        QStringLiteral("yyyyMMdd-HHmmss"));
    const QString prefix = info.absoluteDir().filePath(
        QStringLiteral("%1.backup-v%2-%3").arg(info.fileName(), appVersion(), stamp));
    QString candidate = prefix + QStringLiteral(".json");
    for (int suffix = 2; QFileInfo::exists(candidate); ++suffix)
        candidate = prefix + QStringLiteral("-%1.json").arg(suffix);

    if (!QFile::copy(info.absoluteFilePath(), candidate)) {
        if (error)
            *error = tr("无法生成备份文件：%1").arg(candidate);
        return QString();
    }
    return candidate;
}

bool Persistence::isBackupFileName(const QString &fileName, QString *originalFileName)
{
    static const QRegularExpression pattern(
        QStringLiteral("^(.+)\\.backup-v([0-9A-Za-z][0-9A-Za-z._+-]*)-(\\d{8}-\\d{6})(?:-(\\d+))?\\.json$"));
    const QRegularExpressionMatch match = pattern.match(fileName);
    if (!match.hasMatch())
        return false;
    if (originalFileName)
        *originalFileName = match.captured(1);
    return true;
}
