#ifndef DBCSTATUSICONS_H
#define DBCSTATUSICONS_H

#include "../dbc/dbcdatabase.h"

#include <QIcon>
#include <QString>

inline QString dbcStatusIconResourcePath(DbcDecodeStatus status)
{
    switch (status) {
    case DbcDecodeStatus::NoMatch:
        return QStringLiteral(":/resources/dbc_status/no_match.png");
    case DbcDecodeStatus::Ok:
        return QStringLiteral(":/resources/dbc_status/ok.png");
    case DbcDecodeStatus::Partial:
        return QStringLiteral(":/resources/dbc_status/partial.png");
    case DbcDecodeStatus::Invalid:
        return QStringLiteral(":/resources/dbc_status/invalid.png");
    }
    return QStringLiteral(":/resources/dbc_status/no_match.png");
}

inline QIcon dbcStatusIcon(DbcDecodeStatus status)
{
    return QIcon(dbcStatusIconResourcePath(status));
}

#endif // DBCSTATUSICONS_H
