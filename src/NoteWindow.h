#pragma once

#include "NoteRepository.h"
#include "NoteTypes.h"

#include <QPoint>
#include <QRect>
#include <QWidget>

class QLabel;
class QMenu;
class QColor;
class QTextEdit;
class QTimer;
class QWidget;
class QToolButton;

class NoteWindow : public QWidget
{
    Q_OBJECT

public:
    explicit NoteWindow(NoteData stNote, NoteRepository* pNoteRepository, QWidget* pParent = nullptr);

    NoteData getNoteData() const;
    void setAllowClose(bool bAllowClose);
    void retranslateUi();

signals:
    void sigNoteChanged(const NoteData& stNote);
    void sigCreateNoteRequested();
    void sigShowRecycleBinRequested();
    void sigMoveNoteToRecycleBinRequested(const QString& strNoteId);
    void sigCloseRequested();

protected:
    void closeEvent(QCloseEvent* pEvent) override;
    void moveEvent(QMoveEvent* pEvent) override;
    void resizeEvent(QResizeEvent* pEvent) override;
    void mousePressEvent(QMouseEvent* pEvent) override;
    void mouseMoveEvent(QMouseEvent* pEvent) override;
    void mouseReleaseEvent(QMouseEvent* pEvent) override;
    void leaveEvent(QEvent* pEvent) override;
    bool eventFilter(QObject* pWatched, QEvent* pEvent) override;

private slots:
    void onEditorContentChanged();
    void onEditorFormatChanged();
    void onSaveTimeout();
    void onTogglePinClicked();
    void onMinimizeClicked();
    void onCloseClicked();
    void onFontButtonClicked();
    void onThemeButtonClicked();
    void onRecycleButtonClicked();
    void onInsertImageClicked();
    void onNewNoteClicked();
    void onRecycleBinClicked();
    void onDeleteClicked();

private:
    void initializeUi();
    void applyTheme();
    void updateWordCount();
    void scheduleSave();
    void insertChecklistTemplate();
    void insertBulletListTemplate();
    void insertImage();
    void applyFontPointSize(int nPointSize);
    void applyBold(bool bEnabled);
    void applyItalic(bool bEnabled);
    void applyUnderline(bool bEnabled);
    void applyParagraphStyle(int nStyleLevel);
    void applyTextAlignment(Qt::Alignment enAlignment);
    void applyTextColor(const QColor& colorText);
    void clearFormatting();
    void chooseSystemFont();
    void chooseTextColor();
    void chooseThemeColor();
    void chooseThemeTextColor();
    void chooseThemeAccentColor();
    void resetCustomTheme();
    void buildFontMenu();
    void buildThemeMenu();
    void buildRecycleMenu();
    void closeTransientPanels();
    void insertImageFromLocalPath(const QString& strFilePath);
    bool pasteImageFromClipboard();
    void applyCustomThemeColors(const QColor& colorBackground, const QColor& colorText, const QColor& colorAccent);
    void persistAndEmit();
    void inheritFormatFromAdjacentBlockIfNeeded();
    QString getCurrentFontFamily() const;
    int getCurrentFontPointSize() const;
    void refreshFontPanelState();
    QString buildWindowStyle() const;
    QString buildTitleButtonStyle() const;
    QString buildBottomButtonStyle() const;
    int calculateImageMaxWidth() const;
    QRect getTitleBarRect() const;
    Qt::Edges detectResizeEdges(const QPoint& ptPos) const;
    void updateCursorShape(const QPoint& ptPos);
    void resizeByMouse(const QPoint& ptGlobalPos);
    bool isPointInDragZone(const QPoint& ptPos) const;

private:
    NoteData m_stNote;
    NoteRepository* m_pNoteRepository = nullptr;
    QWidget* m_pCardWidget = nullptr;
    QWidget* m_pTitleBarWidget = nullptr;
    QWidget* m_pIconBadgeWidget = nullptr;
    QLabel* m_pTitleLabel = nullptr;
    QLabel* m_pWordCountLabel = nullptr;
    QTextEdit* m_pEditor = nullptr;
    QToolButton* m_pPinButton = nullptr;
    QToolButton* m_pMinimizeButton = nullptr;
    QToolButton* m_pCloseButton = nullptr;
    QToolButton* m_pNewNoteButton = nullptr;
    QToolButton* m_pFontButton = nullptr;
    QToolButton* m_pThemeButton = nullptr;
    QToolButton* m_pRecycleButton = nullptr;
    QToolButton* m_pInsertImageButton = nullptr;
    QWidget* m_pFontPanel = nullptr;
    QLabel* m_pCurrentFontLabel = nullptr;
    QWidget* m_pThemePanel = nullptr;
    QMenu* m_pRecycleMenu = nullptr;
    QTimer* m_pSaveTimer = nullptr;
    bool m_bAllowClose = false;
    bool m_bDragging = false;
    bool m_bResizing = false;
    bool m_bSyncingInsertionFormat = false;
    QPoint m_ptDragOffset;
    QPoint m_ptResizeStartGlobal;
    QRect m_rectResizeStartGeometry;
    Qt::Edges m_resizeEdges = Qt::Edges();
};
