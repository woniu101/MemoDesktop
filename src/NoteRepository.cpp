#include "NoteRepository.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QCoreApplication>
#include <QUuid>

namespace
{
QString createUuidString()
{
    QString strUuid = QUuid::createUuid().toString();
    strUuid.remove(QLatin1Char('{'));
    strUuid.remove(QLatin1Char('}'));
    return strUuid;
}

QJsonObject noteToJson(const NoteData& stNote)
{
    QJsonObject jsonObject;
    jsonObject.insert(QStringLiteral("id"), stNote.strId);
    jsonObject.insert(QStringLiteral("title"), stNote.strTitle);
    jsonObject.insert(QStringLiteral("contentHtml"), stNote.strContentHtml);
    jsonObject.insert(QStringLiteral("plainText"), stNote.strPlainText);
    jsonObject.insert(QStringLiteral("themeId"), stNote.strThemeId);
    jsonObject.insert(QStringLiteral("customBackgroundColor"), stNote.strCustomBackgroundColor);
    jsonObject.insert(QStringLiteral("customTextColor"), stNote.strCustomTextColor);
    jsonObject.insert(QStringLiteral("customMutedTextColor"), stNote.strCustomMutedTextColor);
    jsonObject.insert(QStringLiteral("customBorderColor"), stNote.strCustomBorderColor);
    jsonObject.insert(QStringLiteral("customAccentColor"), stNote.strCustomAccentColor);
    jsonObject.insert(QStringLiteral("pinned"), stNote.m_bPinned);
    jsonObject.insert(QStringLiteral("deleted"), stNote.m_bDeleted);
    jsonObject.insert(QStringLiteral("windowX"), stNote.m_nWindowX);
    jsonObject.insert(QStringLiteral("windowY"), stNote.m_nWindowY);
    jsonObject.insert(QStringLiteral("windowWidth"), stNote.m_nWindowWidth);
    jsonObject.insert(QStringLiteral("windowHeight"), stNote.m_nWindowHeight);
    jsonObject.insert(QStringLiteral("createdAt"), QString::number(stNote.m_nCreatedAt));
    jsonObject.insert(QStringLiteral("updatedAt"), QString::number(stNote.m_nUpdatedAt));
    jsonObject.insert(QStringLiteral("deletedAt"), QString::number(stNote.m_nDeletedAt));
    return jsonObject;
}

NoteData jsonToNote(const QJsonObject& jsonObject)
{
    NoteData stNote = createDefaultNote();
    stNote.strId = jsonObject.value(QStringLiteral("id")).toString();
    stNote.strTitle = jsonObject.value(QStringLiteral("title")).toString(
        QCoreApplication::translate("NoteRepository", "备忘录")
    );
    stNote.strContentHtml = jsonObject.value(QStringLiteral("contentHtml")).toString();
    stNote.strPlainText = jsonObject.value(QStringLiteral("plainText")).toString();
    stNote.strThemeId = jsonObject.value(QStringLiteral("themeId")).toString(QStringLiteral("warm"));
    stNote.strCustomBackgroundColor = jsonObject.value(QStringLiteral("customBackgroundColor")).toString();
    stNote.strCustomTextColor = jsonObject.value(QStringLiteral("customTextColor")).toString();
    stNote.strCustomMutedTextColor = jsonObject.value(QStringLiteral("customMutedTextColor")).toString();
    stNote.strCustomBorderColor = jsonObject.value(QStringLiteral("customBorderColor")).toString();
    stNote.strCustomAccentColor = jsonObject.value(QStringLiteral("customAccentColor")).toString();
    stNote.m_bPinned = jsonObject.value(QStringLiteral("pinned")).toBool(false);
    stNote.m_bDeleted = jsonObject.value(QStringLiteral("deleted")).toBool(false);
    stNote.m_nWindowX = jsonObject.value(QStringLiteral("windowX")).toInt(100);
    stNote.m_nWindowY = jsonObject.value(QStringLiteral("windowY")).toInt(100);
    stNote.m_nWindowWidth = jsonObject.value(QStringLiteral("windowWidth")).toInt(360);
    stNote.m_nWindowHeight = jsonObject.value(QStringLiteral("windowHeight")).toInt(460);
    stNote.m_nCreatedAt = jsonObject.value(QStringLiteral("createdAt")).toString().toLongLong();
    stNote.m_nUpdatedAt = jsonObject.value(QStringLiteral("updatedAt")).toString().toLongLong();
    stNote.m_nDeletedAt = jsonObject.value(QStringLiteral("deletedAt")).toString().toLongLong();
    return stNote;
}
}

NoteRepository::NoteRepository(QObject* pParent)
    : QObject(pParent)
{
    loadNotes();
}

NoteDataList NoteRepository::getActiveNotes() const
{
    NoteDataList vecNotes;
    for (const NoteData& stNote : m_vecNotes)
    {
        if (!stNote.m_bDeleted)
        {
            vecNotes.append(stNote);
        }
    }

    return vecNotes;
}

NoteDataList NoteRepository::getDeletedNotes() const
{
    NoteDataList vecNotes;
    for (const NoteData& stNote : m_vecNotes)
    {
        if (stNote.m_bDeleted)
        {
            vecNotes.append(stNote);
        }
    }

    return vecNotes;
}

NoteData NoteRepository::getNoteById(const QString& strNoteId) const
{
    const int nIndex = findNoteIndex(strNoteId);
    if (nIndex >= 0)
    {
        return m_vecNotes.at(nIndex);
    }

    return createDefaultNote();
}

bool NoteRepository::upsertNote(NoteData stNote)
{
    if (stNote.strId.isEmpty())
    {
        stNote.strId = createUuidString();
    }

    if (stNote.m_nCreatedAt <= 0)
    {
        stNote.m_nCreatedAt = currentTimestampMs();
    }

    stNote.m_nUpdatedAt = currentTimestampMs();

    const int nIndex = findNoteIndex(stNote.strId);
    if (nIndex >= 0)
    {
        m_vecNotes[nIndex] = stNote;
    }
    else
    {
        m_vecNotes.append(stNote);
    }

    return persistNotes();
}

bool NoteRepository::moveToRecycleBin(const QString& strNoteId)
{
    const int nIndex = findNoteIndex(strNoteId);
    if (nIndex < 0)
    {
        return false;
    }

    m_vecNotes[nIndex].m_bDeleted = true;
    m_vecNotes[nIndex].m_nDeletedAt = currentTimestampMs();
    m_vecNotes[nIndex].m_nUpdatedAt = m_vecNotes[nIndex].m_nDeletedAt;
    return persistNotes();
}

bool NoteRepository::restoreFromRecycleBin(const QString& strNoteId)
{
    const int nIndex = findNoteIndex(strNoteId);
    if (nIndex < 0)
    {
        return false;
    }

    m_vecNotes[nIndex].m_bDeleted = false;
    m_vecNotes[nIndex].m_nDeletedAt = 0;
    m_vecNotes[nIndex].m_nUpdatedAt = currentTimestampMs();
    return persistNotes();
}

bool NoteRepository::deletePermanently(const QString& strNoteId)
{
    const int nIndex = findNoteIndex(strNoteId);
    if (nIndex < 0)
    {
        return false;
    }

    const QString strImageDirPath = QDir(getImagesRootPath()).filePath(strNoteId);
    QDir strImageDir(strImageDirPath);
    if (strImageDir.exists())
    {
        strImageDir.removeRecursively();
    }

    m_vecNotes.removeAt(nIndex);
    return persistNotes();
}

QString NoteRepository::importImage(const QString& strSourceFilePath, const QString& strNoteId, int nMaxWidth) const
{
    if (strSourceFilePath.isEmpty() || strNoteId.isEmpty())
    {
        return QString();
    }

    QImage image(strSourceFilePath);
    if (image.isNull())
    {
        return QString();
    }

    return importImage(image, strNoteId, nMaxWidth);
}

QString NoteRepository::importImage(const QImage& imageSource, const QString& strNoteId, int nMaxWidth) const
{
    if (imageSource.isNull() || strNoteId.isEmpty())
    {
        return QString();
    }

    const int nSafeMaxWidth = qMax(120, nMaxWidth);
    QImage image = imageSource;
    if (image.width() > nSafeMaxWidth)
    {
        image = image.scaledToWidth(nSafeMaxWidth, Qt::SmoothTransformation);
    }

    const QString strNoteImageDirPath = QDir(getImagesRootPath()).filePath(strNoteId);
    QDir().mkpath(strNoteImageDirPath);

    const QString strImageFileName = createUuidString() + QStringLiteral(".png");
    const QString strTargetFilePath = QDir(strNoteImageDirPath).filePath(strImageFileName);
    if (!image.save(strTargetFilePath, "PNG"))
    {
        return QString();
    }

    return strTargetFilePath;
}

bool NoteRepository::loadNotes()
{
    m_vecNotes.clear();

    QFile file(getNotesFilePath());
    if (!file.exists())
    {
        QDir().mkpath(getDataRootPath());
        return true;
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        return false;
    }

    const QJsonDocument jsonDocument = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!jsonDocument.isArray())
    {
        return false;
    }

    const QJsonArray jsonArray = jsonDocument.array();
    for (const QJsonValue& jsonValue : jsonArray)
    {
        if (jsonValue.isObject())
        {
            m_vecNotes.append(jsonToNote(jsonValue.toObject()));
        }
    }

    return true;
}

bool NoteRepository::persistNotes() const
{
    QDir().mkpath(getDataRootPath());
    QDir().mkpath(getImagesRootPath());

    QJsonArray jsonArray;
    for (const NoteData& stNote : m_vecNotes)
    {
        jsonArray.append(noteToJson(stNote));
    }

    QFile file(getNotesFilePath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
    {
        return false;
    }

    file.write(QJsonDocument(jsonArray).toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

int NoteRepository::findNoteIndex(const QString& strNoteId) const
{
    for (int i = 0; i < m_vecNotes.size(); ++i)
    {
        if (m_vecNotes.at(i).strId == strNoteId)
        {
            return i;
        }
    }

    return -1;
}

QString NoteRepository::getDataRootPath() const
{
    const QString strBasePath = QCoreApplication::applicationDirPath();
    return QDir(strBasePath).filePath(QStringLiteral("data"));
}

QString NoteRepository::getNotesFilePath() const
{
    return QDir(getDataRootPath()).filePath(QStringLiteral("notes.json"));
}

QString NoteRepository::getImagesRootPath() const
{
    return QDir(getDataRootPath()).filePath(QStringLiteral("images"));
}
