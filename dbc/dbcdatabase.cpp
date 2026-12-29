#include "dbc/dbcdatabase.h"

// dbclib 的 signalgroup.h 使用 signals 作为形参名；Qt 的关键字宏与其冲突。
#ifdef signals
#undef signals
#endif
#include <dbc/dbcfile.h>

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstring>
#include <limits>

namespace {

enum class SignalIssue {
    None,
    Structural,
    Unsupported
};

int clampedInt(size_t value)
{
    return value > static_cast<size_t>(INT_MAX) ? INT_MAX : static_cast<int>(value);
}

/// 按 DBC 位编号检查一个信号是否会读到宣告长度之外的字节。
bool bitRangeWithin(const DbcSignalDefinition &def, int byteLength)
{
    if (def.bitLength <= 0 || def.bitStart < 0 || byteLength <= 0)
        return false;

    if (def.littleEndian) {
        const qint64 lastBit = static_cast<qint64>(def.bitStart)
                               + static_cast<qint64>(def.bitLength) - 1;
        return lastBit / 8 < byteLength;
    }

    // Motorola：从起始位向低位走，跨字节后跳到下一字节的 bit 7。
    qint64 byte = def.bitStart / 8;
    int bit = def.bitStart % 8;
    for (int i = 0; i < def.bitLength; ++i) {
        if (byte >= byteLength)
            return false;
        --bit;
        if (bit < 0) {
            bit = 7;
            ++byte;
        }
    }
    return true;
}

SignalIssue classifySignal(const DbcSignalDefinition &def, int declaredLength)
{
    if (def.bitLength <= 0 || !bitRangeWithin(def, declaredLength))
        return SignalIssue::Structural;

    if (def.muxRole == DbcMuxRole::ExtendedMultiplexor)
        return SignalIssue::Unsupported;

    switch (def.type) {
    case DbcSignalType::SignedInteger:
    case DbcSignalType::UnsignedInteger:
        if (def.bitLength > 64)
            return SignalIssue::Unsupported;
        break;
    case DbcSignalType::Float:
        if (def.bitLength != 32)
            return SignalIssue::Unsupported;
        break;
    case DbcSignalType::Double:
        if (def.bitLength != 64)
            return SignalIssue::Unsupported;
        break;
    }

    if (def.muxRole == DbcMuxRole::Multiplexor
        && (def.type == DbcSignalType::Float || def.type == DbcSignalType::Double))
        return SignalIssue::Unsupported;

    return SignalIssue::None;
}

QString signalIssueDescription(const DbcSignalDefinition &def, SignalIssue issue)
{
    if (issue == SignalIssue::Structural) {
        if (def.bitLength <= 0)
            return DbcDatabase::tr("信号 %1 的位宽无效").arg(def.name);
        return DbcDatabase::tr("信号 %1 的位域超出报文定义长度").arg(def.name);
    }
    if (def.muxRole == DbcMuxRole::ExtendedMultiplexor)
        return DbcDatabase::tr("信号 %1 使用扩展复用，当前版本不支持").arg(def.name);
    if (def.muxRole == DbcMuxRole::Multiplexor)
        return DbcDatabase::tr("信号 %1 作为复用选择器，但数据类型不受支持").arg(def.name);
    return DbcDatabase::tr("信号 %1 的位宽/数据类型组合不受支持（位宽 %2）")
        .arg(def.name, QString::number(def.bitLength));
}

/// 从 payload 中提取无符号位串。调用前必须已通过 bitRangeWithin。
quint64 extractRawBits(const DbcSignalDefinition &def, const quint8 *payload)
{
    quint64 raw = 0;
    if (def.littleEndian) {
        for (int i = 0; i < def.bitLength; ++i) {
            const int pos = def.bitStart + i;
            const int byte = pos / 8;
            const int bit = pos % 8;
            if ((payload[byte] >> bit) & 1U)
                raw |= (quint64(1) << i);
        }
        return raw;
    }

    int byte = def.bitStart / 8;
    int bit = def.bitStart % 8;
    for (int i = 0; i < def.bitLength; ++i) {
        raw <<= 1;
        if ((payload[byte] >> bit) & 1U)
            raw |= 1U;
        --bit;
        if (bit < 0) {
            bit = 7;
            ++byte;
        }
    }
    return raw;
}

qint64 signedFromBits(quint64 raw, int bitLength)
{
    if (bitLength < 64 && (raw & (quint64(1) << (bitLength - 1))))
        raw |= (~quint64(0)) << bitLength;

    qint64 value = 0;
    std::memcpy(&value, &raw, sizeof(value));
    return value;
}

void appendNote(QString *target, const QString &note)
{
    if (note.isEmpty())
        return;
    if (target && !target->isEmpty())
        *target += DbcDatabase::tr("；");
    if (target)
        *target += note;
}

int decimalPlaces(double value)
{
    if (!std::isfinite(value))
        return 0;
    const double magnitude = std::fabs(value);
    if (magnitude == 0.0 || magnitude >= 1e15)
        return 0;

    QString text = QString::number(magnitude, 'f', 10);
    const int dot = text.indexOf(QLatin1Char('.'));
    if (dot < 0)
        return 0;
    int end = text.size();
    while (end > dot + 1 && text.at(end - 1) == QLatin1Char('0'))
        --end;
    return qMin(end - dot - 1, 9);
}

int signalDisplayDecimals(const DbcSignalDefinition &def)
{
    int decimals = qMax(decimalPlaces(def.scale), decimalPlaces(def.offset));
    if (def.type == DbcSignalType::Float)
        decimals = qMax(decimals, 3);
    else if (def.type == DbcSignalType::Double)
        decimals = qMax(decimals, 6);
    return qBound(0, decimals, 9);
}

struct DecodeOneResult {
    enum class Kind { Ok, Unsupported, Structural };

    Kind kind = Kind::Ok;
    DbcSignalValue value;
    QStringList notes;
    bool partial = false;
};

DecodeOneResult decodeOne(const DbcSignalDefinition &def, const quint8 *payload,
                          int declaredLength)
{
    DecodeOneResult result;
    const SignalIssue issue = classifySignal(def, declaredLength);
    if (issue != SignalIssue::None) {
        result.kind = issue == SignalIssue::Structural
            ? DecodeOneResult::Kind::Structural
            : DecodeOneResult::Kind::Unsupported;
        result.notes.append(signalIssueDescription(def, issue));
        return result;
    }

    const quint64 raw = extractRawBits(def, payload);
    DbcSignalValue &value = result.value;
    value.name = def.name;
    value.unit = def.unit;
    value.rawType = def.type;

    double rawNumeric = 0.0;
    bool hasEnumKey = false;
    qint64 enumKey = 0;

    switch (def.type) {
    case DbcSignalType::SignedInteger: {
        const qint64 signedRaw = signedFromBits(raw, def.bitLength);
        rawNumeric = static_cast<double>(signedRaw);
        value.rawValueText = QString::number(signedRaw);
        hasEnumKey = true;
        enumKey = signedRaw;
        break;
    }
    case DbcSignalType::UnsignedInteger:
        rawNumeric = static_cast<double>(raw);
        value.rawValueText = QString::number(raw);
        if (raw <= static_cast<quint64>(std::numeric_limits<qint64>::max())) {
            hasEnumKey = true;
            enumKey = static_cast<qint64>(raw);
        }
        break;
    case DbcSignalType::Float: {
        const quint32 bits = static_cast<quint32>(raw);
        float f = 0.0f;
        std::memcpy(&f, &bits, sizeof(f));
        rawNumeric = static_cast<double>(f);
        value.rawValueText = QString::number(rawNumeric, 'g', 9);
        break;
    }
    case DbcSignalType::Double: {
        double d = 0.0;
        std::memcpy(&d, &raw, sizeof(d));
        rawNumeric = d;
        value.rawValueText = QString::number(rawNumeric, 'g', 17);
        break;
    }
    }

    value.value = rawNumeric * def.scale + def.offset;
    value.valueText = dbcFormatPhysicalValue(def, value.value);

    if (!def.valueTable.isEmpty()
        && (def.type == DbcSignalType::SignedInteger
            || def.type == DbcSignalType::UnsignedInteger)) {
        if (hasEnumKey && def.valueTable.contains(enumKey)) {
            value.enumText = def.valueTable.value(enumKey);
        } else {
            value.unknownEnum = true;
            const QString note = DbcDatabase::tr("信号 %1 使用了未定义枚举值（保留数值）").arg(def.name);
            appendNote(&value.warning, note);
            result.notes.append(note);
        }
    }

    if (def.maximum > def.minimum
        && (value.value < def.minimum || value.value > def.maximum)) {
        value.outOfRange = true;
        const QString note = DbcDatabase::tr("信号 %1 超出物理范围 [%2, %3]（当前值 %4）")
            .arg(def.name,
                 QString::number(def.minimum, 'g', 15),
                 QString::number(def.maximum, 'g', 15),
                 QString::number(value.value, 'g', 15));
        appendNote(&value.warning, note);
        result.notes.append(note);
        result.partial = true;
    }

    return result;
}

} // namespace

QString dbcDecodeStatusSymbol(DbcDecodeStatus status)
{
    switch (status) {
    case DbcDecodeStatus::NoMatch: return QStringLiteral("?");
    case DbcDecodeStatus::Ok:      return QStringLiteral("✓");
    case DbcDecodeStatus::Partial: return QStringLiteral("!");
    case DbcDecodeStatus::Invalid: return QStringLiteral("×");
    }
    return QStringLiteral("?");
}

QString dbcFormatPhysicalValue(const DbcSignalDefinition &def, double value)
{
    if (!std::isfinite(value))
        return QString::number(value);

    const double normalized = value == 0.0 ? 0.0 : value;
    QString text = QString::number(normalized, 'f', signalDisplayDecimals(def));
    const int dot = text.indexOf(QLatin1Char('.'));
    if (dot >= 0) {
        int end = text.size();
        while (end > dot + 1 && text.at(end - 1) == QLatin1Char('0'))
            --end;
        if (end > dot && text.at(end - 1) == QLatin1Char('.'))
            --end;
        text.truncate(end);
    }
    return text == QLatin1String("-0") ? QStringLiteral("0") : text;
}

DbcDatabase::~DbcDatabase() = default;

quint64 DbcDatabase::frameKey(quint32 id, bool extended)
{
    return (static_cast<quint64>(extended ? 1 : 0) << 32) | static_cast<quint64>(id);
}

int DbcDatabase::signalCount() const
{
    int count = 0;
    for (const DbcMessageDefinition &message : m_messages)
        count += message.signalDefinitions.size();
    return count;
}

const DbcMessageDefinition *DbcDatabase::findMessage(quint32 id, bool extended) const
{
    const auto it = m_messageIndex.constFind(frameKey(id, extended));
    if (it == m_messageIndex.constEnd())
        return nullptr;
    return &m_messages.at(it.value());
}

std::unique_ptr<DbcDatabase> DbcDatabase::load(const QString &filePath,
                                                DbcLoadResult *result)
{
    DbcLoadResult local;
    local.success = false;

    const auto finishFailure = [&]() -> std::unique_ptr<DbcDatabase> {
        if (result)
            *result = local;
        return nullptr;
    };

    if (filePath.trimmed().isEmpty()) {
        local.error = DbcDatabase::tr("未选择 DBC 文件");
        return finishFailure();
    }

    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        local.error = DbcDatabase::tr("DBC 文件不存在：%1").arg(filePath);
        return finishFailure();
    }

    QFile file(info.absoluteFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        local.error = DbcDatabase::tr("无法读取 DBC 文件：%1（%2）")
            .arg(filePath, file.errorString());
        return finishFailure();
    }
    const QByteArray bytes = file.readAll();
    file.close();

    if (bytes.isEmpty()) {
        local.error = DbcDatabase::tr("DBC 文件为空：%1").arg(filePath);
        return finishFailure();
    }
    if (bytes.contains('\0')
        || bytes.startsWith(QByteArray("\xFF\xFE", 2))
        || bytes.startsWith(QByteArray("\xFE\xFF", 2))) {
        local.error = DbcDatabase::tr("DBC 文件包含 NUL 字节或使用 UTF-16 编码，当前不支持：%1")
                          .arg(filePath);
        return finishFailure();
    }
    if (!bytes.contains("BO_")) {
        local.error = DbcDatabase::tr("文件中未找到 BO_ 报文定义：%1").arg(filePath);
        return finishFailure();
    }

    auto database = std::unique_ptr<DbcDatabase>(new DbcDatabase);
    database->m_filePath = info.absoluteFilePath();

    // 每次加载都使用全新的 DbcFile。若解析失败，旧的有效数据库由视图保留。
    dbc::DbcFile parser;
    const std::string nativePath =
        QFile::encodeName(info.absoluteFilePath()).toStdString();
    parser.Filename(nativePath);

    bool parsed = false;
    try {
        parsed = parser.ParseFile();
    } catch (const std::exception &ex) {
        local.error = DbcDatabase::tr("DBC 解析器异常：%1").arg(QString::fromLocal8Bit(ex.what()));
        return finishFailure();
    } catch (...) {
        local.error = DbcDatabase::tr("DBC 解析器发生未知异常");
        return finishFailure();
    }

    const dbc::Network *network = parser.GetNetwork();
    const QString parserError = QString::fromLocal8Bit(parser.LastError().c_str()).trimmed();
    QStringList warnings;

    if (!network) {
        local.error = parserError.isEmpty()
            ? DbcDatabase::tr("DBC 解析失败，且未得到可用定义：%1").arg(filePath)
            : DbcDatabase::tr("DBC 解析失败：%1").arg(parserError);
        return finishFailure();
    }

    // 未完整解析但已经得到可用定义时按“部分支持”启用，并保留解析器诊断。
    if (!parsed) {
        warnings.append(parserError.isEmpty()
            ? DbcDatabase::tr("DBC 文件未完整解析，仅启用已成功读取的定义")
            : DbcDatabase::tr("DBC 文件未完整解析，仅启用已成功读取的定义：%1").arg(parserError));
    }

    for (const auto &entry : network->Messages()) {
        const dbc::Message &source = entry.second;
        const QString messageName = QString::fromStdString(source.Name()).trimmed();
        if (messageName.compare(QStringLiteral("VECTOR__INDEPENDENT_SIG_MSG"),
                                Qt::CaseInsensitive) == 0) {
            // Vector 伪报文不是总线报文，不计入定义与匹配索引。
            continue;
        }

        DbcMessageDefinition message;
        message.name = messageName;
        message.extended = source.IsExtended();
        message.length = clampedInt(source.NofBytes());
        message.comment = QString::fromStdString(source.Comment());
        message.id = static_cast<quint32>(source.CanId()) & 0x1FFFFFFFU;

        QString invalidReason;
        if (message.name.isEmpty())
            invalidReason = DbcDatabase::tr("报文名为空");
        else if (message.extended) {
            const quint64 rawId = source.Ident();
            if ((rawId & ~quint64(0x80000000ULL)) > 0x1FFFFFFFULL)
                invalidReason = DbcDatabase::tr("扩展帧 ID 超出 29 位范围");
        } else if (source.Ident() > 0x7FFULL) {
            invalidReason = DbcDatabase::tr("标准帧 ID 超出 11 位范围");
        }
        if (invalidReason.isEmpty() && message.length > 64)
            invalidReason = DbcDatabase::tr("报文长度 %1 超过 CAN-FD 最大 64 字节")
                                  .arg(QString::number(message.length));
        if (!invalidReason.isEmpty()) {
            message.definitionValid = false;
            message.invalidReason = invalidReason;
            warnings.append(DbcDatabase::tr("报文 %1（ID 0x%2）：%3")
                .arg(message.name.isEmpty() ? DbcDatabase::tr("(未命名)") : message.name,
                     QString::number(message.id, 16).toUpper(), invalidReason));
        }

        bool hasMultiplexor = false;
        bool hasMultiplexed = false;
        for (const auto &sigEntry : source.Signals()) {
            const dbc::Signal &sig = sigEntry.second;
            DbcSignalDefinition def;
            def.name = QString::fromStdString(sig.Name());
            def.unit = QString::fromStdString(sig.Unit());
            def.comment = QString::fromStdString(sig.Comment());
            def.bitStart = clampedInt(sig.BitStart());
            def.bitLength = clampedInt(sig.BitLength());
            def.littleEndian = sig.LittleEndian();
            def.scale = sig.Scale();
            def.offset = sig.Offset();
            def.minimum = sig.Min();
            def.maximum = sig.Max();
            def.muxValue = sig.MuxValue();

            switch (sig.DataType()) {
            case dbc::SignalDataType::SignedData:
                def.type = DbcSignalType::SignedInteger;
                break;
            case dbc::SignalDataType::UnsignedData:
                def.type = DbcSignalType::UnsignedInteger;
                break;
            case dbc::SignalDataType::FloatData:
                def.type = DbcSignalType::Float;
                break;
            case dbc::SignalDataType::DoubleData:
                def.type = DbcSignalType::Double;
                break;
            }

            switch (sig.Mux()) {
            case dbc::MuxType::NotMultiplexed:
                def.muxRole = DbcMuxRole::None;
                break;
            case dbc::MuxType::Multiplexor:
                def.muxRole = DbcMuxRole::Multiplexor;
                hasMultiplexor = true;
                break;
            case dbc::MuxType::Multiplexed:
                def.muxRole = DbcMuxRole::Multiplexed;
                hasMultiplexed = true;
                break;
            case dbc::MuxType::ExtendedMultiplexor:
                def.muxRole = DbcMuxRole::ExtendedMultiplexor;
                break;
            }

            for (const auto &enumEntry : sig.EnumList())
                def.valueTable.insert(enumEntry.first,
                                      QString::fromStdString(enumEntry.second));

            const SignalIssue issue = classifySignal(def, message.length);
            if (issue != SignalIssue::None) {
                warnings.append(DbcDatabase::tr("报文 %1：%2")
                    .arg(message.name, signalIssueDescription(def, issue)));
            }
            message.signalDefinitions.append(def);
        }

        if (hasMultiplexed && !hasMultiplexor) {
            warnings.append(DbcDatabase::tr("报文 %1 含复用信号但缺少复用选择器定义")
                                .arg(message.name));
        }

        std::sort(message.signalDefinitions.begin(), message.signalDefinitions.end(),
                  [](const DbcSignalDefinition &a, const DbcSignalDefinition &b) {
                      if (a.bitStart != b.bitStart)
                          return a.bitStart < b.bitStart;
                      if (a.bitLength != b.bitLength)
                          return a.bitLength < b.bitLength;
                      return a.name < b.name;
                  });

        database->m_messages.append(message);
    }

    if (database->m_messages.isEmpty()) {
        local.error = DbcDatabase::tr("DBC 中没有可用的报文定义：%1").arg(filePath);
        local.warnings = warnings;
        return finishFailure();
    }

    std::sort(database->m_messages.begin(), database->m_messages.end(),
              [](const DbcMessageDefinition &a, const DbcMessageDefinition &b) {
                  if (a.id != b.id)
                      return a.id < b.id;
                  return a.extended < b.extended;
              });

    for (int i = 0; i < database->m_messages.size(); ++i) {
        DbcMessageDefinition &message = database->m_messages[i];
        const quint64 key = frameKey(message.id, message.extended);
        const auto existing = database->m_messageIndex.constFind(key);
        if (existing == database->m_messageIndex.constEnd()) {
            database->m_messageIndex.insert(key, i);
            continue;
        }

        DbcMessageDefinition &first = database->m_messages[existing.value()];
        const QString reason = DbcDatabase::tr("同一 CAN ID 与帧格式存在重复的报文定义");
        first.definitionValid = false;
        first.invalidReason = reason;
        message.definitionValid = false;
        message.invalidReason = reason;
        database->m_ambiguousKeys.insert(key);
        warnings.append(DbcDatabase::tr("报文 %1（ID 0x%2）：%3")
            .arg(message.name, QString::number(message.id, 16).toUpper(), reason));
    }

    const bool hasUsable = std::any_of(database->m_messages.cbegin(),
                                       database->m_messages.cend(),
                                       [](const DbcMessageDefinition &message) {
                                           return message.definitionValid;
                                       });
    if (!hasUsable) {
        local.error = DbcDatabase::tr("DBC 中没有可用的报文定义：%1").arg(filePath);
        local.warnings = warnings;
        return finishFailure();
    }

    database->m_warnings = warnings;
    local.success = true;
    local.error.clear();
    local.warnings = warnings;
    local.messageCount = database->messageCount();
    local.signalCount = database->signalCount();
    if (result)
        *result = local;
    return database;
}

DbcDecodeResult DbcDatabase::decode(const CanMessage &frame) const
{
    DbcDecodeResult result;

    if (frame.type != CanFrameType::StandardData
        && frame.type != CanFrameType::ExtendedData) {
        return result;
    }

    const bool extended = frame.type == CanFrameType::ExtendedData;
    const quint64 key = frameKey(frame.id, extended);
    const auto it = m_messageIndex.constFind(key);
    if (it == m_messageIndex.constEnd())
        return result;

    const DbcMessageDefinition &message = m_messages.at(it.value());
    result.messageName = message.name;
    result.declaredLength = message.length;

    if (m_ambiguousKeys.contains(key)) {
        result.status = DbcDecodeStatus::Invalid;
        result.warnings.append(DbcDatabase::tr("同一 CAN ID 与帧格式存在重复的报文定义"));
        return result;
    }

    if (!message.definitionValid) {
        result.status = DbcDecodeStatus::Invalid;
        result.warnings.append(message.invalidReason);
        return result;
    }

    const int actualLength = qBound(0, static_cast<int>(frame.dlc), 64);
    if (message.length > 64) {
        result.status = DbcDecodeStatus::Invalid;
        result.warnings.append(DbcDatabase::tr("报文长度 %1 超过 CAN-FD 最大 64 字节")
                                   .arg(message.length));
        return result;
    }
    if (actualLength < message.length) {
        result.status = DbcDecodeStatus::Invalid;
        result.warnings.append(DbcDatabase::tr("payload 短于 DBC 定义：收到 %1 字节，定义 %2 字节")
                                   .arg(actualLength).arg(message.length));
        return result;
    }

    bool partial = false;
    if (actualLength > message.length) {
        partial = true;
        result.warnings.append(DbcDatabase::tr("payload 长于 DBC 定义：收到 %1 字节，定义 %2 字节，仅解析定义范围")
                                   .arg(actualLength).arg(message.length));
    }

    const DbcSignalDefinition *selector = nullptr;
    bool hasMultiplexed = false;
    bool hasExtendedMux = false;

    // 先解析普通信号和复用选择器；这些信号在任何 mux 分支下都存在。
    for (const DbcSignalDefinition &def : message.signalDefinitions) {
        if (def.muxRole == DbcMuxRole::Multiplexed) {
            hasMultiplexed = true;
            continue;
        }
        if (def.muxRole == DbcMuxRole::ExtendedMultiplexor) {
            hasExtendedMux = true;
            partial = true;
            result.warnings.append(DbcDatabase::tr("信号 %1 使用扩展复用，当前版本不支持")
                                       .arg(def.name));
            continue;
        }

        DecodeOneResult decoded = decodeOne(def, frame.data, message.length);
        if (decoded.kind == DecodeOneResult::Kind::Structural) {
            result.status = DbcDecodeStatus::Invalid;
            result.signalValues.clear();
            result.warnings.append(decoded.notes);
            return result;
        }
        if (decoded.kind == DecodeOneResult::Kind::Unsupported) {
            partial = true;
            result.warnings.append(decoded.notes);
            continue;
        }

        if (decoded.partial)
            partial = true;
        result.warnings.append(decoded.notes);
        result.signalValues.append(decoded.value);
        if (def.muxRole == DbcMuxRole::Multiplexor && !selector)
            selector = &def;
    }

    if (hasExtendedMux)
        partial = true;

    if (hasMultiplexed) {
        bool selectorIsInteger = false;
        quint64 selectorRaw = 0;
        if (selector) {
            selectorIsInteger = selector->type == DbcSignalType::SignedInteger
                                || selector->type == DbcSignalType::UnsignedInteger;
            if (selectorIsInteger)
                selectorRaw = extractRawBits(*selector, frame.data);
        }

        if (!selector) {
            partial = true;
            result.warnings.append(DbcDatabase::tr("报文含复用信号但缺少复用选择器定义"));
        } else if (!selectorIsInteger) {
            partial = true;
            result.warnings.append(DbcDatabase::tr("复用选择器 %1 不是整数类型，复用的信号未解析")
                                       .arg(selector->name));
        } else {
            bool selectorComparable = true;
            qint64 selectorValue = 0;
            if (selector->type == DbcSignalType::SignedInteger) {
                selectorValue = signedFromBits(selectorRaw, selector->bitLength);
                selectorComparable = selectorValue >= 0;
            } else if (selectorRaw > static_cast<quint64>(std::numeric_limits<qint64>::max())) {
                selectorComparable = false;
            } else {
                selectorValue = static_cast<qint64>(selectorRaw);
            }

            for (const DbcSignalDefinition &def : message.signalDefinitions) {
                if (def.muxRole != DbcMuxRole::Multiplexed)
                    continue;
                if (!selectorComparable || selectorValue != def.muxValue)
                    continue;

                DecodeOneResult decoded = decodeOne(def, frame.data, message.length);
                if (decoded.kind == DecodeOneResult::Kind::Structural) {
                    result.status = DbcDecodeStatus::Invalid;
                    result.signalValues.clear();
                    result.warnings.append(decoded.notes);
                    return result;
                }
                if (decoded.kind == DecodeOneResult::Kind::Unsupported) {
                    partial = true;
                    result.warnings.append(decoded.notes);
                    continue;
                }
                if (decoded.partial)
                    partial = true;
                result.warnings.append(decoded.notes);
                result.signalValues.append(decoded.value);
            }
        }
    }

    result.status = partial ? DbcDecodeStatus::Partial : DbcDecodeStatus::Ok;
    return result;
}
