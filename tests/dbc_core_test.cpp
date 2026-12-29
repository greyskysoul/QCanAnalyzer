#include "dbc/dbcdatabase.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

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

QString fixturePath(const char *name)
{
    return QDir(QString::fromUtf8(DBC_FIXTURE_DIR)).filePath(QString::fromLatin1(name));
}

CanMessage makeFrame(quint32 id, bool extended, const QByteArray &bytes, bool fd = false)
{
    CanMessage msg;
    msg.id = id;
    msg.type = extended ? CanFrameType::ExtendedData : CanFrameType::StandardData;
    msg.dlc = static_cast<uint8_t>(qMin(bytes.size(), 64));
    for (int i = 0; i < msg.dlc; ++i)
        msg.data[i] = static_cast<quint8>(bytes.at(i));
    msg.isFd = fd || msg.dlc > 8;
    return msg;
}

void putLE(QByteArray &bytes, int offset, quint64 value, int count)
{
    for (int i = 0; i < count; ++i)
        bytes[offset + i] = static_cast<char>((value >> (8 * i)) & 0xFFU);
}

void putBE(QByteArray &bytes, int offset, quint64 value, int count)
{
    for (int i = 0; i < count; ++i)
        bytes[offset + i] = static_cast<char>((value >> (8 * (count - 1 - i))) & 0xFFU);
}

void putFloatLE(QByteArray &bytes, int offset, float value)
{
    quint32 bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    putLE(bytes, offset, bits, 4);
}

void putDoubleLE(QByteArray &bytes, int offset, double value)
{
    quint64 bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    putLE(bytes, offset, bits, 8);
}

const DbcSignalValue *findSignal(const DbcDecodeResult &result, const char *name)
{
    const QString wanted = QString::fromLatin1(name);
    for (const DbcSignalValue &signal : result.signalValues) {
        if (signal.name == wanted)
            return &signal;
    }
    return nullptr;
}

void testCoreVectors()
{
    DbcLoadResult load;
    auto db = DbcDatabase::load(fixturePath("core_vectors.dbc"), &load);
    check(db != nullptr, "core_vectors loads");
    check(load.success, "core_vectors load reports success");
    check(load.messageCount == 5, "core_vectors has five messages");
    check(load.signalCount == 25, "core_vectors has 25 signals");
    check(load.warnings.isEmpty(), "core_vectors has no file warnings");
    if (!db)
        return;

    // Intel little-endian / signed / non-byte-aligned / Motorola.
    {
        QByteArray bytes(8, '\0');
        bytes[0] = static_cast<char>(0x2A);
        bytes[1] = static_cast<char>(0xF4);
        bytes[2] = static_cast<char>(0x01);
        bytes[3] = static_cast<char>(0xBC);
        bytes[4] = static_cast<char>(0x7A);
        bytes[5] = static_cast<char>(0x12);
        bytes[6] = static_cast<char>(0x34);
        bytes[7] = static_cast<char>(0x5A);

        const DbcDecodeResult result = db->decode(makeFrame(256, false, bytes));
        check(result.status == DbcDecodeStatus::Ok, "CoreStd decodes Ok");
        check(result.messageName == QStringLiteral("CoreStd"), "CoreStd message name");
        check(result.signalValues.size() == 6, "CoreStd has six decoded signals");
        const DbcSignalValue *leU8 = findSignal(result, "LeU8");
        const DbcSignalValue *leS16 = findSignal(result, "LeS16");
        const DbcSignalValue *leU12 = findSignal(result, "LeU12");
        const DbcSignalValue *leU4 = findSignal(result, "LeU4");
        const DbcSignalValue *beU16 = findSignal(result, "BeU16");
        const DbcSignalValue *beU8 = findSignal(result, "BeU8");
        check(leU8 && leU8->value == 42.0, "LeU8 = 42");
        check(leU8 && leU8->valueText == QStringLiteral("42"),
              "LeU8 formatted valueText");
        check(leS16 && std::fabs(leS16->value - 40.0) < 1e-9, "LeS16 = 40.0");
        check(leS16 && leS16->valueText == QStringLiteral("40"),
              "LeS16 formatted with scale precision");
        check(leS16 && leS16->rawValueText == QStringLiteral("500"), "LeS16 raw text = 500");
        check(leU12 && leU12->value == 2748.0, "LeU12 = 0xABC");
        check(leU4 && leU4->value == 7.0, "LeU4 = 7");
        check(beU16 && std::fabs(beU16->value - 2330.0) < 1e-9, "BeU16 = 2330");
        check(beU16 && beU16->valueText == QStringLiteral("2330"),
              "BeU16 formatted valueText");
        check(beU8 && beU8->value == 90.0, "BeU8 = 90");
    }

    // Motorola big-endian vectors.
    {
        QByteArray bytes(8, '\0');
        bytes[0] = static_cast<char>(0xAB);
        bytes[1] = static_cast<char>(0xC0);
        bytes[2] = static_cast<char>(0x80);
        bytes[3] = static_cast<char>(0x00);
        bytes[4] = static_cast<char>(0x0B);
        bytes[5] = static_cast<char>(0x12);
        bytes[6] = static_cast<char>(0x34);
        bytes[7] = static_cast<char>(0x5B);

        const DbcDecodeResult result = db->decode(makeFrame(288, false, bytes));
        check(result.status == DbcDecodeStatus::Ok, "CoreBe decodes Ok");
        const DbcSignalValue *beU4 = findSignal(result, "BeU4");
        const DbcSignalValue *beU12 = findSignal(result, "BeU12");
        const DbcSignalValue *beS12 = findSignal(result, "BeS12");
        const DbcSignalValue *beU20 = findSignal(result, "BeU20");
        check(beU4 && beU4->value == 11.0, "BeU4 = 11");
        check(beU12 && beU12->value == 2748.0, "BeU12 = 0xABC");
        check(beS12 && beS12->value == -2048.0, "BeS12 = -2048");
        check(beS12 && beS12->rawValueText == QStringLiteral("-2048"), "BeS12 signed raw text");
        check(beU20 && beU20->value == 74565.0, "BeU20 = 0x12345");
    }

    // CAN-FD bytes, 64-bit values, float and double.
    {
        QByteArray bytes(64, '\0');
        putLE(bytes, 8, 0x1234, 2);                 // FdLeU16Far
        putBE(bytes, 10, 0xABCDEF, 3);              // FdBeU24
        putLE(bytes, 16, static_cast<quint32>(-123456789), 4); // FdLeS32
        putBE(bytes, 20, 0x0123456789ABCDEFULL, 8); // FdBeU64
        putLE(bytes, 32, 0xFEDCBA9876543210ULL, 8); // FdU64
        putLE(bytes, 40, static_cast<quint64>(-1234567890123LL), 8); // FdS64
        putFloatLE(bytes, 48, 1.5f);                // FdFloat
        putDoubleLE(bytes, 52, -2.25);              // FdDouble
        putLE(bytes, 60, 0xDEADBEEFULL, 4);         // FdLeU32

        const DbcDecodeResult result = db->decode(makeFrame(512, false, bytes, true));
        check(result.status == DbcDecodeStatus::Ok, "CoreFd decodes Ok");
        check(result.signalValues.size() == 9, "CoreFd has nine signals");

        const DbcSignalValue *far = findSignal(result, "FdLeU16Far");
        const DbcSignalValue *be24 = findSignal(result, "FdBeU24");
        const DbcSignalValue *leS32 = findSignal(result, "FdLeS32");
        const DbcSignalValue *beU64 = findSignal(result, "FdBeU64");
        const DbcSignalValue *u64 = findSignal(result, "FdU64");
        const DbcSignalValue *s64 = findSignal(result, "FdS64");
        const DbcSignalValue *f32 = findSignal(result, "FdFloat");
        const DbcSignalValue *f64 = findSignal(result, "FdDouble");
        const DbcSignalValue *leU32 = findSignal(result, "FdLeU32");

        check(far && std::fabs(far->value - 2331.0) < 1e-9, "FdLeU16Far = 2331");
        check(be24 && be24->value == 0xABCDEF, "FdBeU24 = 0xABCDEF");
        check(leS32 && leS32->value == -123456789.0, "FdLeS32 = -123456789");
        check(beU64 && beU64->rawValueText == QStringLiteral("81985529216486895"),
              "FdBeU64 exact raw text");
        check(u64 && u64->rawValueText == QStringLiteral("18364758544493064720"),
              "FdU64 exact raw text");
        check(s64 && s64->rawValueText == QStringLiteral("-1234567890123"),
              "FdS64 exact raw text");
        check(f32 && std::fabs(f32->value - 1.5) < 1e-12, "FdFloat = 1.5");
        check(f32 && f32->valueText == QStringLiteral("1.5"),
              "FdFloat formatted valueText");
        check(f64 && f64->value == -2.25, "FdDouble = -2.25");
        check(f64 && f64->valueText == QStringLiteral("-2.25"),
              "FdDouble formatted valueText");
        check(leU32 && leU32->value == 3735928559.0, "FdLeU32 = 0xDEADBEEF");
    }

    // Enum, scaled enum, offset, unknown enum and physical range.
    {
        QByteArray bytes(8, '\0');
        bytes[0] = 2;
        bytes[1] = 2;
        bytes[2] = 100;
        DbcDecodeResult result = db->decode(makeFrame(768, false, bytes));
        check(result.status == DbcDecodeStatus::Ok, "CoreEnum decodes Ok");
        const DbcSignalValue *state = findSignal(result, "State");
        const DbcSignalValue *scaled = findSignal(result, "ScaledState");
        const DbcSignalValue *temp = findSignal(result, "Temp");
        check(state && state->value == 2.0 && state->enumText == QStringLiteral("Fault"),
              "State enum = Fault");
        check(scaled && std::fabs(scaled->value - 1.0) < 1e-9
                  && scaled->enumText == QStringLiteral("Two"),
              "ScaledState keeps scaled numeric value and enum text");
        check(scaled && scaled->valueText == QStringLiteral("1"),
              "ScaledState formatted valueText");
        check(temp && std::fabs(temp->value - 60.0) < 1e-9, "Temp = raw 100 - 40");
        check(temp && temp->valueText == QStringLiteral("60"),
              "Temp formatted valueText");

        bytes[0] = 7;
        bytes[1] = 0;
        result = db->decode(makeFrame(768, false, bytes));
        check(result.status == DbcDecodeStatus::Ok, "unknown enum does not fail frame");
        state = findSignal(result, "State");
        check(state && state->value == 7.0, "unknown enum keeps numeric value");
        check(state && state->unknownEnum && state->enumText.isEmpty(),
              "unknown enum is flagged");
        check(!result.warnings.isEmpty(), "unknown enum is explained in warnings");
    }

    // Basic multiplexing: only the active branch appears, with no stale values.
    {
        QByteArray bytes(8, '\0');
        bytes[0] = 0;
        bytes[1] = 77;
        DbcDecodeResult result = db->decode(makeFrame(1024, false, bytes));
        check(result.status == DbcDecodeStatus::Ok, "mux branch 0 decodes Ok");
        check(result.signalValues.size() == 2, "mux branch 0 has selector and one signal");
        const DbcSignalValue *a = findSignal(result, "MuxA");
        check(a && a->value == 77.0, "MuxA = 77");
        check(findSignal(result, "MuxB") == nullptr, "inactive mux B is absent");

        bytes[0] = 1;
        bytes[1] = static_cast<char>(0x34);
        bytes[2] = static_cast<char>(0x12);
        result = db->decode(makeFrame(1024, false, bytes));
        check(result.status == DbcDecodeStatus::Ok, "mux branch 1 decodes Ok");
        check(result.signalValues.size() == 2, "mux branch 1 has selector and one signal");
        const DbcSignalValue *b = findSignal(result, "MuxB");
        check(b && b->value == 4660.0, "MuxB = 0x1234");
        check(findSignal(result, "MuxA") == nullptr, "inactive mux A is absent after switch");

        bytes[0] = 2;
        result = db->decode(makeFrame(1024, false, bytes));
        check(result.status == DbcDecodeStatus::Ok, "mux branch without definition is Ok");
        check(result.signalValues.size() == 1 && findSignal(result, "Selector"),
              "mux branch without definition exposes only selector");
    }
}

void testLengthsAndFormat()
{
    DbcLoadResult load;
    auto db = DbcDatabase::load(fixturePath("core_vectors.dbc"), &load);
    check(db != nullptr, "core_vectors reloads for length tests");
    if (!db)
        return;

    const QByteArray shortBytes(4, '\0');
    DbcDecodeResult result = db->decode(makeFrame(256, false, shortBytes));
    check(result.status == DbcDecodeStatus::Invalid, "short payload is Invalid");
    check(result.signalValues.isEmpty(), "short payload exposes no signal");
    check(!result.warnings.isEmpty(), "short payload has diagnostics");

    QByteArray longBytes(12, '\0');
    longBytes[0] = 9;
    result = db->decode(makeFrame(256, false, longBytes));
    check(result.status == DbcDecodeStatus::Partial, "long payload is Partial");
    check(result.signalValues.size() == 6, "long payload still decodes declared signals");
    check(!result.warnings.isEmpty(), "long payload has diagnostics");
    const DbcSignalValue *leU8 = findSignal(result, "LeU8");
    check(leU8 && leU8->value == 9.0, "long payload decodes within declared bytes");

    auto collision = DbcDatabase::load(fixturePath("id_collision.dbc"), &load);
    check(collision != nullptr, "id_collision loads");
    if (collision) {
        QByteArray bytes(8, '\0');
        bytes[0] = 5;
        result = collision->decode(makeFrame(0x123, false, bytes));
        check(result.status == DbcDecodeStatus::Ok, "standard frame matches standard definition");
        check(result.messageName == QStringLiteral("CollisionStd"), "standard collision message");
        const DbcSignalValue *stdSig = findSignal(result, "StdSig");
        check(stdSig && stdSig->value == 5.0, "standard signal scales by 1");

        result = collision->decode(makeFrame(0x123, true, bytes));
        check(result.status == DbcDecodeStatus::Ok, "extended frame matches extended definition");
        check(result.messageName == QStringLiteral("CollisionExt"), "extended collision message");
        const DbcSignalValue *extSig = findSignal(result, "ExtSig");
        check(extSig && extSig->value == 10.0, "extended signal scales by 2");
    }

    auto onlyExt = DbcDatabase::load(fixturePath("only_ext.dbc"), &load);
    check(onlyExt != nullptr, "only_ext loads");
    if (onlyExt) {
        QByteArray bytes(8, '\0');
        result = onlyExt->decode(makeFrame(0x91, false, bytes));
        check(result.status == DbcDecodeStatus::NoMatch,
              "standard frame does not match extended-only definition");
        result = onlyExt->decode(makeFrame(0x91, true, bytes));
        check(result.status == DbcDecodeStatus::Ok, "extended frame matches extended-only definition");
    }

    result = db->decode(makeFrame(0x7FF, false, QByteArray(8, '\0')));
    check(result.status == DbcDecodeStatus::NoMatch, "unknown ID is NoMatch");
    CanMessage remote = makeFrame(256, false, QByteArray(8, '\0'));
    remote.type = CanFrameType::Remote;
    result = db->decode(remote);
    check(result.status == DbcDecodeStatus::NoMatch, "remote frame is not decoded as data");
}

void testDiagnosticsAndUnsupportedSignals()
{
    DbcLoadResult load;
    auto rangeDb = DbcDatabase::load(fixturePath("out_of_range.dbc"), &load);
    check(rangeDb != nullptr, "out_of_range loads");
    check(load.success && load.warnings.isEmpty(), "out_of_range has no file warnings");
    if (rangeDb) {
        QByteArray bytes(8, '\0');
        bytes[0] = 150;
        bytes[1] = 7;
        DbcDecodeResult result = rangeDb->decode(makeFrame(1280, false, bytes));
        check(result.status == DbcDecodeStatus::Partial, "range/unknown enum frame is Partial");
        check(result.signalValues.size() == 2, "range frame keeps both decoded signals");
        const DbcSignalValue *limited = findSignal(result, "Limited");
        const DbcSignalValue *enumSig = findSignal(result, "EnumSig");
        check(limited && limited->value == 150.0 && limited->outOfRange,
              "out-of-range value is retained and flagged");
        check(enumSig && enumSig->value == 7.0 && enumSig->unknownEnum,
              "unknown enum value is retained and flagged");

        bytes[0] = 5;
        bytes[1] = 0;
        result = rangeDb->decode(makeFrame(1280, false, bytes));
        check(result.status == DbcDecodeStatus::Ok, "in-range frame is Ok");
        limited = findSignal(result, "Limited");
        enumSig = findSignal(result, "EnumSig");
        check(limited && !limited->outOfRange, "in-range value is not flagged");
        check(enumSig && enumSig->enumText == QStringLiteral("Zero"), "known enum text");
    }

    auto boundDb = DbcDatabase::load(fixturePath("invalid_bounds.dbc"), &load);
    check(boundDb != nullptr, "invalid_bounds still loads for matching");
    check(!load.warnings.isEmpty(), "invalid_bounds reports file diagnostics");
    if (boundDb) {
        const DbcDecodeResult result = boundDb->decode(makeFrame(16, false, QByteArray(1, '\0')));
        check(result.status == DbcDecodeStatus::Invalid, "out-of-bounds signal definition is Invalid");
        check(result.signalValues.isEmpty(), "invalid definition exposes no decoded signal");
    }

    auto inactiveDb = DbcDatabase::load(fixturePath("inactive_invalid.dbc"), &load);
    check(inactiveDb != nullptr, "inactive_invalid loads");
    check(!load.warnings.isEmpty(), "inactive invalid branch produces file warning");
    if (inactiveDb) {
        QByteArray bytes(8, '\0');
        DbcDecodeResult result = inactiveDb->decode(makeFrame(17, false, bytes));
        check(result.status == DbcDecodeStatus::Ok, "valid mux branch is not poisoned by inactive bad branch");
        check(result.signalValues.size() == 2, "valid mux branch decodes selector and mux signal");
        bytes[0] = 1;
        result = inactiveDb->decode(makeFrame(17, false, bytes));
        check(result.status == DbcDecodeStatus::Invalid, "active invalid mux branch is Invalid");
        check(result.signalValues.isEmpty(), "active invalid branch exposes no signals");
    }

    auto floatDb = DbcDatabase::load(fixturePath("unsupported_float.dbc"), &load);
    check(floatDb != nullptr, "unsupported_float loads with usable definitions");
    check(!load.warnings.isEmpty(), "unsupported half float produces file warning");
    if (floatDb) {
        QByteArray bytes(8, '\0');
        bytes[0] = 9;
        const DbcDecodeResult result = floatDb->decode(makeFrame(32, false, bytes));
        check(result.status == DbcDecodeStatus::Partial, "half float yields Partial frame");
        check(result.signalValues.size() == 1, "supported sibling signal still decodes");
        const DbcSignalValue *good = findSignal(result, "Good");
        check(good && good->value == 9.0, "supported sibling value is correct");
        check(findSignal(result, "HalfFloat") == nullptr, "unsupported signal is not decoded");
    }

    auto partialDb = DbcDatabase::load(fixturePath("partial_syntax.dbc"), &load);
    check(partialDb != nullptr, "partially parsed DBC still activates usable definitions");
    check(load.success && !load.warnings.isEmpty(), "partial parse retains parser diagnostic");
    if (partialDb) {
        QByteArray bytes(8, '\0');
        bytes[0] = 11;
        const DbcDecodeResult result = partialDb->decode(makeFrame(256, false, bytes));
        check(result.status == DbcDecodeStatus::Ok, "definitions before parse error decode normally");
        const DbcSignalValue *signal = findSignal(result, "GoodSig");
        check(signal && signal->value == 11.0, "partial parse decoded signal value");
    }
}

void testLoadFailures()
{
    DbcLoadResult load;
    check(!DbcDatabase::load(fixturePath("does_not_exist.dbc"), &load),
          "missing file fails to load");
    check(!load.error.isEmpty(), "missing file has error text");
    check(!DbcDatabase::load(fixturePath("invalid_only.dbc"), &load),
          "DBC with only invalid messages fails to load");
    check(!load.error.isEmpty(), "all-invalid file has error text");
    check(!load.warnings.isEmpty(), "all-invalid file retains diagnostics");

    QTemporaryDir temp;
    check(temp.isValid(), "temporary directory available");
    if (!temp.isValid())
        return;

    auto writeFile = [&temp](const QString &name, const QByteArray &bytes) {
        const QString path = temp.filePath(name);
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly))
            return QString();
        file.write(bytes);
        file.close();
        return path;
    };

    const QString emptyPath = writeFile(QStringLiteral("empty.dbc"), QByteArray());
    check(!DbcDatabase::load(emptyPath, &load), "empty DBC fails to load");
    check(!load.error.isEmpty(), "empty DBC has error text");

    QByteArray utf16("\xFF\xFE", 2);
    utf16.append("VERSION \"1\"\0B\0O\0_\0", 20);
    const QString utf16Path = writeFile(QStringLiteral("utf16.dbc"), utf16);
    check(!DbcDatabase::load(utf16Path, &load), "UTF-16 DBC fails without entering parser");
    check(!load.error.isEmpty(), "UTF-16 DBC has error text");

    const QString garbagePath = writeFile(QStringLiteral("garbage.dbc"),
                                          QByteArray("this is not a DBC file"));
    check(!DbcDatabase::load(garbagePath, &load), "garbage DBC fails to load");
    check(!load.error.isEmpty(), "garbage DBC has error text");

    const QString versionOnly = writeFile(QStringLiteral("version_only.dbc"),
                                          QByteArray("VERSION \"1.0\"\n"));
    check(!DbcDatabase::load(versionOnly, &load), "version-only DBC has no usable definitions");
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    testCoreVectors();
    testLengthsAndFormat();
    testDiagnosticsAndUnsupportedSignals();
    testLoadFailures();

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
