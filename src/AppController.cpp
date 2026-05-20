#include "AppController.h"

#include "ThemeManager.h"
#include "NoteWindow.h"
#include "RecycleBinDialog.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QMap>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QScreen>
#include <QSettings>
#include <QStyle>
#include <QSystemTrayIcon>
#include <QTranslator>
#include <QUuid>
#include <QVBoxLayout>

namespace
{
QString createUuidString()
{
    QString strUuid = QUuid::createUuid().toString();
    strUuid.remove(QLatin1Char('{'));
    strUuid.remove(QLatin1Char('}'));
    return strUuid;
}

QColor mixColor(const QColor& colorFirst, const QColor& colorSecond, qreal fRatio)
{
    const qreal fClampedRatio = qBound(0.0, fRatio, 1.0);
    return QColor(
        static_cast<int>(colorFirst.red() * (1.0 - fClampedRatio) + colorSecond.red() * fClampedRatio),
        static_cast<int>(colorFirst.green() * (1.0 - fClampedRatio) + colorSecond.green() * fClampedRatio),
        static_cast<int>(colorFirst.blue() * (1.0 - fClampedRatio) + colorSecond.blue() * fClampedRatio),
        static_cast<int>(colorFirst.alpha() * (1.0 - fClampedRatio) + colorSecond.alpha() * fClampedRatio)
    );
}

qreal calculateColorLuminance(const QColor& colorValue)
{
    return 0.299 * colorValue.redF() + 0.587 * colorValue.greenF() + 0.114 * colorValue.blueF();
}

ThemeDefinition buildDialogThemeDefinition(const NoteData& stNote)
{
    if (stNote.strThemeId != QStringLiteral("custom"))
    {
        return ThemeManager::getTheme(stNote.strThemeId);
    }

    const QColor colorBackground = QColor(stNote.strCustomBackgroundColor);
    const QColor colorText = QColor(stNote.strCustomTextColor);
    const QColor colorMuted = QColor(stNote.strCustomMutedTextColor);
    const QColor colorBorder = QColor(stNote.strCustomBorderColor);
    const QColor colorAccent = QColor(stNote.strCustomAccentColor);

    ThemeDefinition stTheme;
    stTheme.strId = QStringLiteral("custom");
    stTheme.strName = QCoreApplication::translate("AppController", "自定义");
    stTheme.strBackgroundColor = colorBackground.isValid() ? colorBackground.name() : QStringLiteral("#F6F1E6");
    stTheme.strTextColor = colorText.isValid() ? colorText.name() : QStringLiteral("#383838");
    stTheme.strMutedTextColor = colorMuted.isValid() ? colorMuted.name() : QStringLiteral("#8A857C");
    stTheme.strBorderColor = colorBorder.isValid() ? colorBorder.name() : QStringLiteral("#E4D7C4");
    stTheme.strAccentColor = colorAccent.isValid() ? colorAccent.name() : QStringLiteral("#D2AE4C");
    return stTheme;
}

class CloseActionDialog : public QDialog
{
public:
    enum class ResultAction
    {
        Cancel,
        HideToTray,
        ExitApplication
    };

    explicit CloseActionDialog(const ThemeDefinition& stTheme, QWidget* pParent = nullptr)
        : QDialog(pParent)
    {
        setWindowTitle(QCoreApplication::translate("AppController", "关闭备忘录"));
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
        setAttribute(Qt::WA_TranslucentBackground, true);
        resize(420, 248);

        const QColor colorBackground(stTheme.strBackgroundColor);
        const QColor colorText(stTheme.strTextColor);
        const QColor colorMuted(stTheme.strMutedTextColor);
        const QColor colorBorder(stTheme.strBorderColor);
        const QColor colorAccent(stTheme.strAccentColor);
        const bool bIsDarkTheme = calculateColorLuminance(colorBackground) < 0.55;
        const QColor colorBackgroundTop = mixColor(
            colorBackground,
            bIsDarkTheme ? QColor("#FFFFFF") : QColor("#FFF8EE"),
            bIsDarkTheme ? 0.12 : 0.20
        );
        const QColor colorBackgroundBottom = mixColor(
            colorBackground,
            bIsDarkTheme ? QColor("#1F2024") : QColor("#E7D8C0"),
            bIsDarkTheme ? 0.18 : 0.12
        );
        const QColor colorButtonBackground = mixColor(
            colorBackground,
            bIsDarkTheme ? QColor("#FFFFFF") : QColor("#FFFDF7"),
            bIsDarkTheme ? 0.10 : 0.34
        );
        const QColor colorButtonHover = mixColor(colorButtonBackground, colorAccent, bIsDarkTheme ? 0.18 : 0.12);
        const QColor colorButtonPressed = mixColor(colorButtonBackground, colorAccent, bIsDarkTheme ? 0.30 : 0.22);
        const QColor colorIndicatorBackground = mixColor(
            colorBackground,
            bIsDarkTheme ? QColor("#FFFFFF") : QColor("#FFFDF7"),
            bIsDarkTheme ? 0.12 : 0.32
        );
        const QColor colorCloseHover = mixColor(colorBorder, colorAccent, bIsDarkTheme ? 0.24 : 0.18);

        QVBoxLayout* pWindowLayout = new QVBoxLayout(this);
        pWindowLayout->setContentsMargins(18, 18, 18, 18);
        pWindowLayout->setSpacing(0);

        m_pCardWidget = new QWidget(this);
        m_pCardWidget->setObjectName(QStringLiteral("closeActionCard"));
        pWindowLayout->addWidget(m_pCardWidget);

        QGraphicsDropShadowEffect* pShadowEffect = new QGraphicsDropShadowEffect(this);
        pShadowEffect->setBlurRadius(42);
        pShadowEffect->setOffset(0, 14);
        pShadowEffect->setColor(QColor(27, 24, 20, 28));
        m_pCardWidget->setGraphicsEffect(pShadowEffect);

        QVBoxLayout* pCardLayout = new QVBoxLayout(m_pCardWidget);
        pCardLayout->setContentsMargins(24, 20, 24, 20);
        pCardLayout->setSpacing(0);

        m_pHeaderWidget = new QWidget(m_pCardWidget);
        m_pHeaderWidget->installEventFilter(this);

        QHBoxLayout* pHeaderLayout = new QHBoxLayout(m_pHeaderWidget);
        pHeaderLayout->setContentsMargins(0, 0, 0, 0);
        pHeaderLayout->setSpacing(10);

        m_pTitleLabel = new QLabel(QCoreApplication::translate("AppController", "关闭备忘录"), m_pHeaderWidget);
        m_pTitleLabel->installEventFilter(this);
        QPushButton* pCloseButton = new QPushButton(QLatin1String("x"), m_pHeaderWidget);
        pCloseButton->setCursor(Qt::PointingHandCursor);
        pCloseButton->setFixedSize(24, 24);

        pHeaderLayout->addWidget(m_pTitleLabel);
        pHeaderLayout->addStretch();
        pHeaderLayout->addWidget(pCloseButton);

        QWidget* pContentWidget = new QWidget(m_pCardWidget);
        QHBoxLayout* pContentLayout = new QHBoxLayout(pContentWidget);
        pContentLayout->setContentsMargins(0, 18, 0, 0);
        pContentLayout->setSpacing(16);

        QLabel* pIconLabel = new QLabel(QLatin1String("?"), pContentWidget);
        pIconLabel->setAlignment(Qt::AlignCenter);
        pIconLabel->setFixedSize(34, 34);

        QWidget* pTextWidget = new QWidget(pContentWidget);
        QVBoxLayout* pTextLayout = new QVBoxLayout(pTextWidget);
        pTextLayout->setContentsMargins(0, 0, 0, 0);
        pTextLayout->setSpacing(8);

        m_pMainLabel = new QLabel(
            QCoreApplication::translate("AppController", "点击右上角关闭后，希望执行什么操作？"),
            pTextWidget
        );
        m_pMainLabel->setWordWrap(true);
        m_pHintLabel = new QLabel(
            QCoreApplication::translate("AppController", "你可以选择最小化到托盘，或直接退出程序。"),
            pTextWidget
        );
        m_pHintLabel->setWordWrap(true);

        QWidget* pCheckRowWidget = new QWidget(pTextWidget);
        QHBoxLayout* pCheckRowLayout = new QHBoxLayout(pCheckRowWidget);
        pCheckRowLayout->setContentsMargins(0, 0, 0, 0);
        pCheckRowLayout->setSpacing(8);

        m_pNoPromptButton = new QPushButton(pCheckRowWidget);
        m_pNoPromptButton->setObjectName(QStringLiteral("noPromptCheckButton"));
        m_pNoPromptButton->setCheckable(true);
        m_pNoPromptButton->setCursor(Qt::PointingHandCursor);
        m_pNoPromptButton->setFixedSize(20, 20);

        QLabel* pCheckLabel = new QLabel(QCoreApplication::translate("AppController", "不再提示"), pCheckRowWidget);
        pCheckLabel->setStyleSheet(QString(
            "font-family: 'Microsoft YaHei UI';"
            "font-size: 12px;"
            "color: %1;"
        ).arg(colorMuted.name()));
        pCheckLabel->setCursor(Qt::PointingHandCursor);

        pCheckRowLayout->addWidget(m_pNoPromptButton);
        pCheckRowLayout->addWidget(pCheckLabel);
        pCheckRowLayout->addStretch();

        pTextLayout->addWidget(m_pMainLabel);
        pTextLayout->addWidget(m_pHintLabel);
        pTextLayout->addSpacing(8);
        pTextLayout->addWidget(pCheckRowWidget);

        pContentLayout->addWidget(pIconLabel, 0, Qt::AlignTop);
        pContentLayout->addWidget(pTextWidget, 1);

        QHBoxLayout* pButtonLayout = new QHBoxLayout();
        pButtonLayout->setContentsMargins(0, 18, 0, 0);
        pButtonLayout->setSpacing(10);
        pButtonLayout->addStretch();

        m_pHideButton = new QPushButton(QCoreApplication::translate("AppController", "最小化到托盘"), m_pCardWidget);
        m_pExitButton = new QPushButton(QCoreApplication::translate("AppController", "直接退出"), m_pCardWidget);
        m_pCancelButton = new QPushButton(QCoreApplication::translate("AppController", "取消"), m_pCardWidget);
        m_pHideButton->setDefault(true);
        m_pHideButton->setAutoDefault(true);

        pButtonLayout->addWidget(m_pHideButton);
        pButtonLayout->addWidget(m_pExitButton);
        pButtonLayout->addWidget(m_pCancelButton);

        pCardLayout->addWidget(m_pHeaderWidget);
        pCardLayout->addWidget(pContentWidget);
        pCardLayout->addLayout(pButtonLayout);

        QString strDialogStyle = QString(
            "QDialog { background: transparent; }"
            "#closeActionCard {"
            "background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 %1, stop:1 %2);"
            "border: 1px solid %3;"
            "border-radius: 20px;"
            "}"
            "QLabel {"
            "background: transparent;"
            "border: none;"
            "font-family: 'Microsoft YaHei UI';"
            "color: %4;"
            "}"
            "#noPromptCheckButton {"
            "min-width: 20px;"
            "max-width: 20px;"
            "min-height: 20px;"
            "max-height: 20px;"
            "padding: 0px;"
            "border-radius: 5px;"
            "border: 1px solid %5;"
            "background: %6;"
            "font-family: 'Microsoft YaHei UI';"
            "font-size: 13px;"
            "font-weight: 700;"
            "color: transparent;"
            "}"
            "#noPromptCheckButton:hover {"
            "background: %7;"
            "}"
            "#noPromptCheckButton:checked {"
            "background: %8;"
            "border: 1px solid %8;"
            "color: %9;"
            "}"
            "#noPromptCheckButton:checked:hover {"
            "background: %10;"
            "border: 1px solid %10;"
            "}"
            "QPushButton {"
            "min-width: 92px;"
            "padding: 8px 16px;"
            "border-radius: 10px;"
            "border: 1px solid %11;"
            "background: %12;"
            "font-family: 'Microsoft YaHei UI';"
            "font-size: 12px;"
            "color: %4;"
            "}"
            "QPushButton:hover { background: %13; }"
            "QPushButton:pressed { background: %14; }"
        );
        strDialogStyle = strDialogStyle.arg(colorBackgroundTop.name());
        strDialogStyle = strDialogStyle.arg(colorBackgroundBottom.name());
        strDialogStyle = strDialogStyle.arg(colorBorder.name());
        strDialogStyle = strDialogStyle.arg(colorText.name());
        strDialogStyle = strDialogStyle.arg(mixColor(colorBorder, colorBackground, 0.12).name());
        strDialogStyle = strDialogStyle.arg(colorIndicatorBackground.name());
        strDialogStyle = strDialogStyle.arg(colorButtonHover.name());
        strDialogStyle = strDialogStyle.arg(colorAccent.name());
        strDialogStyle = strDialogStyle.arg(
            bIsDarkTheme ? QStringLiteral("#F7F2EB") : QStringLiteral("#FFFFFF")
        );
        strDialogStyle = strDialogStyle.arg(mixColor(colorAccent, colorButtonHover, 0.18).name());
        strDialogStyle = strDialogStyle.arg(mixColor(colorBorder, colorBackground, 0.18).name());
        strDialogStyle = strDialogStyle.arg(colorButtonBackground.name());
        strDialogStyle = strDialogStyle.arg(colorButtonHover.name());
        strDialogStyle = strDialogStyle.arg(colorButtonPressed.name());
        setStyleSheet(strDialogStyle);

        m_pTitleLabel->setStyleSheet(QString(
            "font-size: 16px;"
            "font-weight: 700;"
            "color: %1;"
        ).arg(colorText.name()));
        m_pMainLabel->setStyleSheet(QString(
            "font-size: 14px;"
            "font-weight: 600;"
            "color: %1;"
        ).arg(colorText.name()));
        m_pHintLabel->setStyleSheet(QString(
            "font-size: 12px;"
            "color: %1;"
        ).arg(colorMuted.name()));
        pIconLabel->setStyleSheet(QString(
            "font-size: 22px;"
            "font-weight: 700;"
            "color: %1;"
            "background: %2;"
            "border-radius: 17px;"
        ).arg(
            bIsDarkTheme ? QStringLiteral("#F7F2EB") : QStringLiteral("#FFFFFF"),
            colorAccent.name()
        ));
        pCloseButton->setStyleSheet(QString(
            "QPushButton {"
            "min-width: 24px;"
            "padding: 0px;"
            "border-radius: 7px;"
            "border: none;"
            "background: transparent;"
            "font-family: 'Microsoft YaHei UI';"
            "font-size: 14px;"
            "color: %1;"
            "}"
            "QPushButton:hover { background: %2; }"
        ).arg(
            colorMuted.name(),
            colorCloseHover.name()
        ));

        m_pNoPromptButton->setText(QStringLiteral("✓"));

        connect(m_pHideButton, &QPushButton::clicked, this, [this]() {
            m_enResultAction = ResultAction::HideToTray;
            accept();
        });
        connect(m_pExitButton, &QPushButton::clicked, this, [this]() {
            m_enResultAction = ResultAction::ExitApplication;
            accept();
        });
        connect(m_pCancelButton, &QPushButton::clicked, this, [this]() {
            m_enResultAction = ResultAction::Cancel;
            reject();
        });
        connect(pCloseButton, &QPushButton::clicked, this, [this]() {
            m_enResultAction = ResultAction::Cancel;
            reject();
        });
        pCheckLabel->installEventFilter(this);
        m_pCheckLabel = pCheckLabel;
    }

    ResultAction getResultAction() const
    {
        return m_enResultAction;
    }

    bool shouldSkipPrompt() const
    {
        return m_pNoPromptButton != nullptr && m_pNoPromptButton->isChecked();
    }

protected:
    void changeEvent(QEvent* pEvent) override
    {
        if (pEvent != nullptr && pEvent->type() == QEvent::LanguageChange)
        {
            retranslateUi();
        }

        QDialog::changeEvent(pEvent);
    }

    bool eventFilter(QObject* pWatched, QEvent* pEvent) override
    {
        if (pWatched == m_pCheckLabel && pEvent->type() == QEvent::MouseButtonRelease)
        {
            if (m_pNoPromptButton != nullptr)
            {
                m_pNoPromptButton->click();
            }
            return true;
        }

        if (pWatched == m_pHeaderWidget && pEvent->type() == QEvent::MouseButtonPress)
        {
            QMouseEvent* pMouseEvent = static_cast<QMouseEvent*>(pEvent);
            if (pMouseEvent->button() == Qt::LeftButton)
            {
                m_bDragging = true;
                m_ptDragOffset = pMouseEvent->globalPos() - frameGeometry().topLeft();
                return true;
            }
        }

        if (pWatched == m_pHeaderWidget && pEvent->type() == QEvent::MouseMove)
        {
            QMouseEvent* pMouseEvent = static_cast<QMouseEvent*>(pEvent);
            if (m_bDragging && (pMouseEvent->buttons() & Qt::LeftButton))
            {
                move(pMouseEvent->globalPos() - m_ptDragOffset);
                return true;
            }
        }

        if (pWatched == m_pHeaderWidget && pEvent->type() == QEvent::MouseButtonRelease)
        {
            m_bDragging = false;
            return true;
        }

        return QDialog::eventFilter(pWatched, pEvent);
    }

private:
    void retranslateUi()
    {
        setWindowTitle(QCoreApplication::translate("AppController", "关闭备忘录"));

        if (m_pTitleLabel != nullptr)
        {
            m_pTitleLabel->setText(QCoreApplication::translate("AppController", "关闭备忘录"));
        }

        if (m_pMainLabel != nullptr)
        {
            m_pMainLabel->setText(QCoreApplication::translate("AppController", "点击右上角关闭后，希望执行什么操作？"));
        }

        if (m_pHintLabel != nullptr)
        {
            m_pHintLabel->setText(QCoreApplication::translate("AppController", "你可以选择最小化到托盘，或直接退出程序。"));
        }

        if (m_pCheckLabel != nullptr)
        {
            m_pCheckLabel->setText(QCoreApplication::translate("AppController", "不再提示"));
        }

        if (m_pHideButton != nullptr)
        {
            m_pHideButton->setText(QCoreApplication::translate("AppController", "最小化到托盘"));
        }

        if (m_pExitButton != nullptr)
        {
            m_pExitButton->setText(QCoreApplication::translate("AppController", "直接退出"));
        }

        if (m_pCancelButton != nullptr)
        {
            m_pCancelButton->setText(QCoreApplication::translate("AppController", "取消"));
        }
    }

private:
    QWidget* m_pCardWidget = nullptr;
    QWidget* m_pHeaderWidget = nullptr;
    QLabel* m_pTitleLabel = nullptr;
    QLabel* m_pMainLabel = nullptr;
    QLabel* m_pHintLabel = nullptr;
    QPushButton* m_pNoPromptButton = nullptr;
    QLabel* m_pCheckLabel = nullptr;
    QPushButton* m_pHideButton = nullptr;
    QPushButton* m_pExitButton = nullptr;
    QPushButton* m_pCancelButton = nullptr;
    ResultAction m_enResultAction = ResultAction::Cancel;
    bool m_bDragging = false;
    QPoint m_ptDragOffset;
};
}

AppController::AppController(QObject* pParent)
    : QObject(pParent)
{
    m_pTranslator = new QTranslator(this);
}

AppController::~AppController()
{
    m_bExiting = true;
    for (NoteWindow* pWindow : m_mapNoteWindows)
    {
        if (pWindow != nullptr)
        {
            pWindow->setAllowClose(true);
            pWindow->close();
        }
    }
}

void AppController::initialize()
{
    loadUiSettings();
    applyLanguage(m_strLanguageOption, false, false);
    createTrayIcon();

    const NoteDataList vecActiveNotes = m_noteRepository.getActiveNotes();
    if (vecActiveNotes.isEmpty())
    {
        createOrShowNote(buildNewNote());
    }
    else
    {
        for (const NoteData& stNote : vecActiveNotes)
        {
            createOrShowNote(stNote, false);
        }

        onShowAllNotesRequested();
    }
}

void AppController::onCreateNoteRequested()
{
    createOrShowNote(buildNewNote());
}

void AppController::onShowAllNotesRequested()
{
    for (NoteWindow* pWindow : m_mapNoteWindows)
    {
        if (pWindow == nullptr)
        {
            continue;
        }

        pWindow->show();
        pWindow->raise();
        pWindow->activateWindow();
    }
}

void AppController::onShowRecycleBinRequested()
{
    if (m_pRecycleBinDialog == nullptr)
    {
        m_pRecycleBinDialog = new RecycleBinDialog();
        connect(m_pRecycleBinDialog, &RecycleBinDialog::sigRestoreRequested, this, &AppController::onRecycleRestoreRequested);
        connect(m_pRecycleBinDialog, &RecycleBinDialog::sigDeleteRequested, this, &AppController::onRecycleDeleteRequested);
    }

    refreshRecycleBinDialog();
    m_pRecycleBinDialog->show();
    m_pRecycleBinDialog->raise();
    m_pRecycleBinDialog->activateWindow();
}

void AppController::onWindowCloseRequested()
{
    if (!confirmCloseAction())
    {
        return;
    }

    if (m_enCloseAction == CloseAction::ExitApplication)
    {
        onExitRequested();
        return;
    }

    hideAllWindowsToTray();
}

void AppController::onExitRequested()
{
    m_bExiting = true;

    for (NoteWindow* pWindow : m_mapNoteWindows)
    {
        if (pWindow != nullptr)
        {
            m_noteRepository.upsertNote(pWindow->getNoteData());
            pWindow->setAllowClose(true);
            pWindow->close();
        }
    }

    if (m_pTrayIcon != nullptr)
    {
        m_pTrayIcon->hide();
    }

    qApp->quit();
}

void AppController::onNoteChanged(const NoteData& stNote)
{
    m_noteRepository.upsertNote(stNote);
}

void AppController::onMoveNoteToRecycleBinRequested(const QString& strNoteId)
{
    if (strNoteId.isEmpty())
    {
        return;
    }

    m_noteRepository.moveToRecycleBin(strNoteId);
    closeAndDeleteWindow(strNoteId);
    refreshRecycleBinDialog();
    onShowRecycleBinRequested();

    if (m_noteRepository.getActiveNotes().isEmpty())
    {
        createOrShowNote(buildNewNote());
    }
}

void AppController::onRecycleRestoreRequested(const QString& strNoteId)
{
    if (!m_noteRepository.restoreFromRecycleBin(strNoteId))
    {
        return;
    }

    createOrShowNote(m_noteRepository.getNoteById(strNoteId));
    refreshRecycleBinDialog();
}

void AppController::onRecycleDeleteRequested(const QString& strNoteId)
{
    if (!m_noteRepository.deletePermanently(strNoteId))
    {
        return;
    }

    refreshRecycleBinDialog();
}

void AppController::createTrayIcon()
{
    m_pTrayIcon = new QSystemTrayIcon(this);
    m_pTrayMenu = new QMenu();
    m_pTrayIcon->setContextMenu(m_pTrayMenu);
    m_pTrayIcon->setToolTip(QStringLiteral("MemoDesktop"));
    const QIcon iconTray = qApp->windowIcon().isNull()
        ? qApp->style()->standardIcon(QStyle::SP_FileDialogDetailedView)
        : qApp->windowIcon();
    m_pTrayIcon->setIcon(iconTray);
    refreshTrayMenu();
    m_pTrayIcon->show();

    connect(m_pTrayIcon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason enReason) {
        if (enReason == QSystemTrayIcon::Trigger)
        {
            onShowAllNotesRequested();
        }
    });
}

void AppController::createOrShowNote(NoteData stNote, bool bActivateWindow)
{
    if (stNote.strId.isEmpty())
    {
        stNote.strId = createUuidString();
    }

    if (stNote.m_nCreatedAt <= 0)
    {
        stNote.m_nCreatedAt = currentTimestampMs();
    }

    if (stNote.m_nWindowWidth <= 0)
    {
        stNote.m_nWindowWidth = 384;
    }

    if (stNote.m_nWindowHeight <= 0)
    {
        stNote.m_nWindowHeight = 560;
    }

    if (m_mapNoteWindows.contains(stNote.strId))
    {
        NoteWindow* pExistingWindow = m_mapNoteWindows.value(stNote.strId);
        if (pExistingWindow != nullptr)
        {
            pExistingWindow->show();
            if (bActivateWindow)
            {
                pExistingWindow->raise();
                pExistingWindow->activateWindow();
            }
        }
        return;
    }

    NoteWindow* pNoteWindow = new NoteWindow(stNote, &m_noteRepository);
    m_mapNoteWindows.insert(stNote.strId, pNoteWindow);

    connect(pNoteWindow, &NoteWindow::sigNoteChanged, this, &AppController::onNoteChanged);
    connect(pNoteWindow, &NoteWindow::sigCreateNoteRequested, this, &AppController::onCreateNoteRequested);
    connect(pNoteWindow, &NoteWindow::sigShowRecycleBinRequested, this, &AppController::onShowRecycleBinRequested);
    connect(pNoteWindow, &NoteWindow::sigMoveNoteToRecycleBinRequested, this, &AppController::onMoveNoteToRecycleBinRequested);
    connect(pNoteWindow, &NoteWindow::sigCloseRequested, this, &AppController::onWindowCloseRequested);

    connect(pNoteWindow, &QObject::destroyed, this, [this, stNote]() {
        m_mapNoteWindows.remove(stNote.strId);
    });

    m_noteRepository.upsertNote(pNoteWindow->getNoteData());
    pNoteWindow->show();

    if (bActivateWindow)
    {
        pNoteWindow->raise();
        pNoteWindow->activateWindow();
    }
}

NoteData AppController::buildNewNote() const
{
    NoteData stNote = createDefaultNote();
    stNote.strId = createUuidString();

    const QList<QScreen*> listScreens = qApp->screens();
    if (!listScreens.isEmpty())
    {
        const QRect rectAvailable = listScreens.first()->availableGeometry();
        stNote.m_nWindowX = rectAvailable.x() + 80 + (m_mapNoteWindows.size() % 6) * 36;
        stNote.m_nWindowY = rectAvailable.y() + 80 + (m_mapNoteWindows.size() % 6) * 28;
    }

    return stNote;
}

void AppController::refreshRecycleBinDialog()
{
    if (m_pRecycleBinDialog != nullptr)
    {
        m_pRecycleBinDialog->refreshNotes(m_noteRepository.getDeletedNotes());
    }
}

void AppController::closeAndDeleteWindow(const QString& strNoteId)
{
    NoteWindow* pWindow = m_mapNoteWindows.take(strNoteId);
    if (pWindow == nullptr)
    {
        return;
    }

    disconnect(pWindow, nullptr, this, nullptr);
    pWindow->setAllowClose(true);
    pWindow->close();
    pWindow->deleteLater();
}

void AppController::hideAllWindowsToTray()
{
    for (NoteWindow* pWindow : m_mapNoteWindows)
    {
        if (pWindow != nullptr)
        {
            pWindow->hide();
        }
    }

    if (m_pRecycleBinDialog != nullptr)
    {
        m_pRecycleBinDialog->hide();
    }

    if (m_pTrayIcon != nullptr)
    {
        m_pTrayIcon->show();
        m_pTrayIcon->showMessage(
            QStringLiteral("MemoDesktop"),
            tr("程序已最小化到托盘，可通过托盘图标重新打开。"),
            QSystemTrayIcon::Information,
            1800
        );
    }
}

bool AppController::confirmCloseAction()
{
    if (!m_bPromptBeforeClose)
    {
        return true;
    }

    NoteData stThemeSource = createDefaultNote();
    if (NoteWindow* pSenderWindow = qobject_cast<NoteWindow*>(sender()))
    {
        stThemeSource = pSenderWindow->getNoteData();
    }
    else if (NoteWindow* pActiveWindow = qobject_cast<NoteWindow*>(qApp->activeWindow()))
    {
        stThemeSource = pActiveWindow->getNoteData();
    }

    const ThemeDefinition stTheme = buildDialogThemeDefinition(stThemeSource);
    CloseActionDialog dialog(stTheme, qApp->activeWindow());
    if (dialog.exec() != QDialog::Accepted)
    {
        return false;
    }

    m_enCloseAction = dialog.getResultAction() == CloseActionDialog::ResultAction::ExitApplication
        ? CloseAction::ExitApplication
        : CloseAction::HideToTray;

    if (dialog.shouldSkipPrompt())
    {
        m_bPromptBeforeClose = false;
        saveUiSettings();
    }

    return true;
}

void AppController::loadUiSettings()
{
    QSettings settings(getUiSettingsFilePath(), QSettings::IniFormat);
    settings.setIniCodec("UTF-8");

    m_bPromptBeforeClose = settings.value(QStringLiteral("close/promptBeforeClose"), true).toBool();
    const int nCloseAction = settings.value(
        QStringLiteral("close/action"),
        static_cast<int>(CloseAction::HideToTray)
    ).toInt();

    m_enCloseAction = nCloseAction == static_cast<int>(CloseAction::ExitApplication)
        ? CloseAction::ExitApplication
        : CloseAction::HideToTray;

    const QString strLanguageOption = settings.value(QStringLiteral("app/language"), QStringLiteral("system")).toString();
    m_strLanguageOption = isValidLanguageOption(strLanguageOption)
        ? strLanguageOption
        : QStringLiteral("system");
}

void AppController::saveUiSettings() const
{
    QSettings settings(getUiSettingsFilePath(), QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    settings.setValue(QStringLiteral("close/promptBeforeClose"), m_bPromptBeforeClose);
    settings.setValue(QStringLiteral("close/action"), static_cast<int>(m_enCloseAction));
    settings.setValue(QStringLiteral("app/language"), m_strLanguageOption);
    settings.sync();
}

QString AppController::getUiSettingsFilePath() const
{
    const QString strDataDirPath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("data"));
    QDir().mkpath(strDataDirPath);
    return QDir(strDataDirPath).filePath(QStringLiteral("MemoDesktop.ini"));
}

void AppController::refreshTrayMenu()
{
    if (m_pTrayMenu == nullptr)
    {
        return;
    }

    m_pTrayMenu->clear();

    QAction* pCreateAction = m_pTrayMenu->addAction(tr("新建便签"));
    QAction* pShowAction = m_pTrayMenu->addAction(tr("显示全部便签"));
    QAction* pRecycleAction = m_pTrayMenu->addAction(tr("回收站"));
    m_pTrayMenu->addSeparator();

    QMenu* pLanguageMenu = m_pTrayMenu->addMenu(tr("语言"));
    QActionGroup* pLanguageGroup = new QActionGroup(pLanguageMenu);
    pLanguageGroup->setExclusive(true);

    const auto addLanguageAction = [this, pLanguageMenu, pLanguageGroup](const QString& strLanguageOption, const QString& strText) {
        QAction* pAction = pLanguageMenu->addAction(strText);
        pAction->setCheckable(true);
        pAction->setChecked(m_strLanguageOption == strLanguageOption);
        pAction->setData(strLanguageOption);
        pLanguageGroup->addAction(pAction);

        connect(pAction, &QAction::triggered, this, [this, strLanguageOption]() {
            applyLanguage(strLanguageOption, true, true);
        });
    };

    addLanguageAction(QStringLiteral("system"), tr("跟随系统"));
    addLanguageAction(QStringLiteral("zh_CN"), tr("简体中文"));
    addLanguageAction(QStringLiteral("en"), tr("English"));

    m_pTrayMenu->addSeparator();
    QAction* pExitAction = m_pTrayMenu->addAction(tr("退出"));

    connect(pCreateAction, &QAction::triggered, this, &AppController::onCreateNoteRequested);
    connect(pShowAction, &QAction::triggered, this, &AppController::onShowAllNotesRequested);
    connect(pRecycleAction, &QAction::triggered, this, &AppController::onShowRecycleBinRequested);
    connect(pExitAction, &QAction::triggered, this, &AppController::onExitRequested);
}

bool AppController::isValidLanguageOption(const QString& strLanguageOption) const
{
    return strLanguageOption == QStringLiteral("system")
        || strLanguageOption == QStringLiteral("zh_CN")
        || strLanguageOption == QStringLiteral("en");
}

QLocale AppController::buildTargetLocale() const
{
    if (m_strLanguageOption == QStringLiteral("zh_CN"))
    {
        return QLocale(QLocale::Chinese, QLocale::China);
    }

    if (m_strLanguageOption == QStringLiteral("en"))
    {
        return QLocale(QLocale::English);
    }

    return QLocale::system();
}

bool AppController::applyLanguage(const QString& strLanguageOption, bool bPersistSetting, bool bShowNotice)
{
    if (!isValidLanguageOption(strLanguageOption))
    {
        return false;
    }

    m_strLanguageOption = strLanguageOption;

    if (m_pTranslator != nullptr)
    {
        qApp->removeTranslator(m_pTranslator);
    }

    const QString strTranslationDir = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("translations"));
    const QLocale locale = buildTargetLocale();
    bool bLoaded = false;
    if (m_pTranslator != nullptr)
    {
        bLoaded = m_pTranslator->load(locale, QStringLiteral("MemoDesktop"), QStringLiteral("_"), strTranslationDir);
        if (bLoaded)
        {
            qApp->installTranslator(m_pTranslator);
        }
    }

    if (bPersistSetting)
    {
        saveUiSettings();
    }

    refreshTrayMenu();
    retranslateOpenWindows();

    if (m_pTrayIcon != nullptr)
    {
        m_pTrayIcon->setToolTip(qApp->applicationName());
    }

    if (bShowNotice && m_pTrayIcon != nullptr)
    {
        m_pTrayIcon->showMessage(
            qApp->applicationName(),
            tr("语言已切换。"),
            QSystemTrayIcon::Information,
            1600
        );
    }

    return bLoaded || m_strLanguageOption == QStringLiteral("system");
}

void AppController::retranslateOpenWindows()
{
    for (NoteWindow* pWindow : m_mapNoteWindows)
    {
        if (pWindow == nullptr)
        {
            continue;
        }

        NoteData stNote = pWindow->getNoteData();
        if (isDefaultNoteTitle(stNote.strTitle))
        {
            stNote.strTitle = defaultNoteTitle();
            m_noteRepository.upsertNote(stNote);
        }

        pWindow->retranslateUi();
    }

    if (m_pRecycleBinDialog != nullptr)
    {
        m_pRecycleBinDialog->retranslateUi();
        refreshRecycleBinDialog();
    }
}
