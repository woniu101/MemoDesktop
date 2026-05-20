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
    bool m_bPinned = false;
    bool m_bDeleted = false;
    int m_nWindowX = 0;
    int m_nWindowY = 0;
    int m_nWindowWidth = 384;
    int m_nWindowHeight = 560;
    qint64 m_nCreatedAt = 0;
    qint64 m_nUpdatedAt = 0;
    qint64 m_nDeletedAt = 0;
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
    stNote.m_nWindowWidth = 384;
    stNote.m_nWindowHeight = 560;
    stNote.m_nCreatedAt = currentTimestampMs();
    stNote.m_nUpdatedAt = stNote.m_nCreatedAt;
    return stNote;
}

using NoteDataList = QVector<NoteData>;
