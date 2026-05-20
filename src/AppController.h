#pragma once

#include "NoteRepository.h"

#include <QLocale>
#include <QObject>
#include <QMap>

class NoteWindow;
class QMenu;
class QSystemTrayIcon;
class RecycleBinDialog;
class QTranslator;

class AppController : public QObject
{
    Q_OBJECT

public:
    explicit AppController(QObject* pParent = nullptr);
    ~AppController() override;

    void initialize();

private slots:
    void onCreateNoteRequested();
    void onShowAllNotesRequested();
    void onShowRecycleBinRequested();
    void onWindowCloseRequested();
    void onExitRequested();

    void onNoteChanged(const NoteData& stNote);
    void onMoveNoteToRecycleBinRequested(const QString& strNoteId);
    void onRecycleRestoreRequested(const QString& strNoteId);
    void onRecycleDeleteRequested(const QString& strNoteId);

private:
    enum class CloseAction
    {
        HideToTray = 0,
        ExitApplication = 1
    };

    void createTrayIcon();
    void createOrShowNote(NoteData stNote, bool bActivateWindow = true);
    NoteData buildNewNote() const;
    void refreshRecycleBinDialog();
    void closeAndDeleteWindow(const QString& strNoteId);
    void hideAllWindowsToTray();
    bool confirmCloseAction();
    void loadUiSettings();
    void saveUiSettings() const;
    QString getUiSettingsFilePath() const;
    void refreshTrayMenu();
    bool isValidLanguageOption(const QString& strLanguageOption) const;
    QLocale buildTargetLocale() const;
    bool applyLanguage(const QString& strLanguageOption, bool bPersistSetting, bool bShowNotice);
    void retranslateOpenWindows();

private:
    NoteRepository m_noteRepository;
    QSystemTrayIcon* m_pTrayIcon = nullptr;
    QMenu* m_pTrayMenu = nullptr;
    RecycleBinDialog* m_pRecycleBinDialog = nullptr;
    QMap<QString, NoteWindow*> m_mapNoteWindows;
    QTranslator* m_pTranslator = nullptr;
    bool m_bExiting = false;
    bool m_bPromptBeforeClose = true;
    CloseAction m_enCloseAction = CloseAction::HideToTray;
    QString m_strLanguageOption = QStringLiteral("system");
};
