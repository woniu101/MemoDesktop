#pragma once

#include "NoteTypes.h"

#include <QDialog>
#include <QPoint>

class QListWidget;
class QLabel;
class QPushButton;
class QWidget;

class RecycleBinDialog : public QDialog
{
    Q_OBJECT

public:
    explicit RecycleBinDialog(QWidget* pParent = nullptr);

    void refreshNotes(const NoteDataList& vecNotes);
    void retranslateUi();

protected:
    bool eventFilter(QObject* pWatched, QEvent* pEvent) override;

signals:
    void sigRestoreRequested(const QString& strNoteId);
    void sigDeleteRequested(const QString& strNoteId);

private slots:
    void onRestoreClicked();
    void onDeleteClicked();
    void onSelectionChanged();
    void onItemDoubleClicked();

private:
    void updateEmptyState();
    bool isPointInDragZone(const QPoint& ptPos) const;
    QString getSelectedNoteId() const;

private:
    QWidget* m_pCardWidget = nullptr;
    QWidget* m_pHeaderWidget = nullptr;
    QLabel* m_pTitleLabel = nullptr;
    QLabel* m_pHintLabel = nullptr;
    QLabel* m_pEmptyLabel = nullptr;
    QListWidget* m_pNoteListWidget = nullptr;
    QPushButton* m_pRestoreButton = nullptr;
    QPushButton* m_pDeleteButton = nullptr;
    QPushButton* m_pCloseButton = nullptr;
    bool m_bDragging = false;
    QPoint m_ptDragOffset;
};
