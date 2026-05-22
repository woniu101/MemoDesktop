#pragma once

#include <QCoreApplication>
#include <QDateTime>
#include <QString>
#include <QVector>

struct ThemeDefinition
{
    QString strId;
    QString strName;
    QString strBackgroundColor;
    QString strTextColor;
    QString strMutedTextColor;
    QString strBorderColor;
    QString strAccentColor;
};

struct NoteData
{
    QString strId;
    QString strTitle;
    QString strContentHtml;
    QString strPlainText;
    QString strThemeId;
    QString strCustomBackgroundColor;
    QString strCustomTextColor;
    QString strCustomMutedTextColor;
    QString strCustomBorderColor;
    QString strCustomAccentColor;
    bool bPinned = false;
    bool bDeleted = false;
    int nWindowX = 0;
    int nWindowY = 0;
    int nWindowWidth = 384;
    int nWindowHeight = 560;
    qint64 nCreatedAt = 0;
    qint64 nUpdatedAt = 0;
    qint64 nDeletedAt = 0;
};

inline qint64 currentTimestampMs()
{
    return QDateTime::currentMSecsSinceEpoch();
}

inline QString defaultNoteTitle()
{
    return QCoreApplication::translate("NoteTypes", "备忘录");
}

inline bool isDefaultNoteTitle(const QString& strTitle)
{
    return strTitle.isEmpty()
        || strTitle == QStringLiteral("备忘录")
        || strTitle == QStringLiteral("Notes")
        || strTitle == defaultNoteTitle();
}

inline NoteData createDefaultNote()
{
    NoteData stNote;
    stNote.strTitle = defaultNoteTitle();
    stNote.strThemeId = QStringLiteral("warm");
    stNote.nWindowWidth = 384;
    stNote.nWindowHeight = 560;
    stNote.nCreatedAt = currentTimestampMs();
    stNote.nUpdatedAt = stNote.nCreatedAt;
    return stNote;
}

using NoteDataList = QVector<NoteData>;
