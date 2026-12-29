#ifndef DBC_DATABASE_H
#define DBC_DATABASE_H

#include "can/canmessage.h"

#include <QCoreApplication>
#include <QHash>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QtGlobal>

#include <memory>

/// raw 帧在 active DBC 下的四个解析状态。
enum class DbcDecodeStatus {
    NoMatch,  // ? 当前 DBC 中没有匹配的报文定义
    Ok,       // ✓ 匹配成功，当前有效信号全部成功解码
    Partial,  // ! 匹配成功，但只有部分信号可解码或存在警告
    Invalid   // × 匹配成功，但 payload 不足或定义结构无效
};

QString dbcDecodeStatusSymbol(DbcDecodeStatus status);

enum class DbcSignalType {
    SignedInteger,
    UnsignedInteger,
    Float,
    Double
};

enum class DbcMuxRole {
    None,
    Multiplexor,
    Multiplexed,
    ExtendedMultiplexor
};

struct DbcSignalDefinition {
    QString name;
    QString unit;
    QString comment;
    int bitStart = 0;
    int bitLength = 0;
    bool littleEndian = true;
    DbcSignalType type = DbcSignalType::UnsignedInteger;
    double scale = 1.0;
    double offset = 0.0;
    double minimum = 0.0;
    double maximum = 0.0;
    DbcMuxRole muxRole = DbcMuxRole::None;
    int muxValue = 0;
    QMap<qint64, QString> valueTable;
};

struct DbcMessageDefinition {
    quint32 id = 0;
    bool extended = false;
    QString name;
    QString comment;
    int length = 0;
    bool definitionValid = true;
    QString invalidReason;
    QVector<DbcSignalDefinition> signalDefinitions;
};

/// 按信号 scale/offset 精度格式化物理值，供实时监视与帧详情复用。
QString dbcFormatPhysicalValue(const DbcSignalDefinition &def, double value);

struct DbcSignalValue {
    QString name;
    QString unit;
    QString enumText;
    QString rawValueText;
    QString valueText;
    QString warning;
    double value = 0.0;
    DbcSignalType rawType = DbcSignalType::UnsignedInteger;
    bool outOfRange = false;
    bool unknownEnum = false;
};

struct DbcDecodeResult {
    DbcDecodeStatus status = DbcDecodeStatus::NoMatch;
    QString messageName;
    int declaredLength = 0;
    QVector<DbcSignalValue> signalValues;
    QStringList warnings;
};

struct DbcLoadResult {
    bool success = false;
    QString error;
    QStringList warnings;
    int messageCount = 0;
    int signalCount = 0;
};

/// 一个视图独立持有的 DBC 定义与四态解码入口。
///
/// 数据库通过新的 DbcFile 对象加载后再整体交换，加载失败时不会破坏旧对象。
/// 信号位提取由上层完成，从而在调用前校验 payload、位域宽度和类型，并显式
/// 处理 mux 活动分支、旧值残留、物理范围与未知枚举。
class DbcDatabase
{
public:
    Q_DECLARE_TR_FUNCTIONS(DbcDatabase)
public:

    ~DbcDatabase();

    DbcDatabase(const DbcDatabase &) = delete;
    DbcDatabase &operator=(const DbcDatabase &) = delete;

    /// 解析文件。失败时返回空指针并在 result 中给出原因/诊断。
    static std::unique_ptr<DbcDatabase> load(const QString &filePath,
                                              DbcLoadResult *result = nullptr);

    const QString &filePath() const { return m_filePath; }
    const QStringList &warnings() const { return m_warnings; }
    const QVector<DbcMessageDefinition> &messages() const { return m_messages; }
    int messageCount() const { return m_messages.size(); }
    int signalCount() const;

    const DbcMessageDefinition *findMessage(quint32 id, bool extended) const;

    /// 解释一帧。仅标准/扩展数据帧参与 DBC 匹配。
    DbcDecodeResult decode(const CanMessage &frame) const;

private:
    DbcDatabase() = default;

    static quint64 frameKey(quint32 id, bool extended);

    QString m_filePath;
    QVector<DbcMessageDefinition> m_messages;
    QHash<quint64, int> m_messageIndex;
    QSet<quint64> m_ambiguousKeys;
    QStringList m_warnings;
};

#endif // DBC_DATABASE_H
