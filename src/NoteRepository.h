#pragma once

#include "NoteTypes.h"

#include <QObject>

class QImage;

class NoteRepository : public QObject
{
    Q_OBJECT

public:
    explicit NoteRepository(QObject* pParent = nullptr);

    NoteDataList getActiveNotes() const;
    NoteDataList getDeletedNotes() const;
    NoteData getNoteById(const QString& strNoteId) const;

    bool upsertNote(NoteData stNote);
    bool moveToRecycleBin(const QString& strNoteId);
    bool restoreFromRecycleBin(const QString& strNoteId);
    bool deletePermanently(const QString& strNoteId);

    QString importImage(const QString& strSourceFilePath, const QString& strNoteId, int nMaxWidth) const;
    QString importImage(const QImage& imageSource, const QString& strNoteId, int nMaxWidth) const;

private:
    bool loadNotes();
    bool persistNotes() const;
    int findNoteIndex(const QString& strNoteId) const;

    QString getDataRootPath() const;
    QString getNotesFilePath() const;
    QString getImagesRootPath() const;

private:
    NoteDataList m_vecNotes;
};
