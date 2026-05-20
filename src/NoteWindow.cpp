#include "NoteWindow.h"

#include "ThemeManager.h"

#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QClipboard>
#include <QCloseEvent>
#include <QColorDialog>
#include <QCoreApplication>
#include <QEvent>
#include <QFileDialog>
#include <QFont>
#include <QFontDialog>
#include <QFrame>
#include <QGridLayout>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QKeyEvent>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QMoveEvent>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QShortcut>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextFragment>
#include <QTextLayout>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

namespace
{
const int kShadowMargin = 18;
const int kResizeBorder = 14;
const int kCornerRadius = 20;
const int kTitleBarHeight = 36;

enum class IconType
{
    NoteBadge,
    Pin,
    Minimize,
    Close,
    Add,
    Palette,
    Recycle,
    Image
};

QString createTitleText()
{
    return QCoreApplication::translate("NoteWindow", "备忘录");
}

QString createPlaceholderText()
{
    return QCoreApplication::translate("NoteWindow", "写点什么吧...");
}

QString createDeleteTitle()
{
    return QCoreApplication::translate("NoteWindow", "删除便签");
}

QString createDeleteMessage()
{
    return QCoreApplication::translate("NoteWindow", "确认将当前便签移动到回收站吗？");
}

QString createWordCountText(int nCount)
{
    return QCoreApplication::translate("NoteWindow", "字数：%1").arg(nCount);
}

QString createSelectImageTitle()
{
    return QCoreApplication::translate("NoteWindow", "选择图片");
}

QString createImageFilterText()
{
    return QCoreApplication::translate("NoteWindow", "图片文件 (*.png *.jpg *.jpeg *.bmp)");
}

QString createInsertFailedTitle()
{
    return QCoreApplication::translate("NoteWindow", "插入失败");
}

QString createInsertFailedMessage()
{
    return QCoreApplication::translate("NoteWindow", "图片保存失败，请重试。");
}

QString createChecklistText()
{
    return QCoreApplication::translate("NoteWindow", "&#9744; 新待办");
}

QString createBulletItemText()
{
    return QCoreApplication::translate("NoteWindow", "新条目");
}

QString colorToCss(const QColor& colorValue)
{
    return colorValue.name(QColor::HexArgb);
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

ThemeDefinition buildCustomThemeDefinition(const NoteData& stNote)
{
    const QColor colorBackground = QColor(stNote.strCustomBackgroundColor);
    const QColor colorText = QColor(stNote.strCustomTextColor);
    const QColor colorMuted = QColor(stNote.strCustomMutedTextColor);
    const QColor colorBorder = QColor(stNote.strCustomBorderColor);
    const QColor colorAccent = QColor(stNote.strCustomAccentColor);

    ThemeDefinition stTheme;
    stTheme.strId = QStringLiteral("custom");
    stTheme.strName = QCoreApplication::translate("NoteWindow", "自定义");
    stTheme.strBackgroundColor = colorBackground.isValid() ? colorBackground.name() : QStringLiteral("#F6F1E6");
    stTheme.strTextColor = colorText.isValid() ? colorText.name() : QStringLiteral("#383838");
    stTheme.strMutedTextColor = colorMuted.isValid() ? colorMuted.name() : QStringLiteral("#8A857C");
    stTheme.strBorderColor = colorBorder.isValid() ? colorBorder.name() : QStringLiteral("#E4D7C4");
    stTheme.strAccentColor = colorAccent.isValid() ? colorAccent.name() : QStringLiteral("#D2AE4C");
    return stTheme;
}

QColor defaultCustomThemeBackground(const NoteData& stNote)
{
    if (!stNote.strCustomBackgroundColor.isEmpty())
    {
        return QColor(stNote.strCustomBackgroundColor);
    }
    return QColor(ThemeManager::getTheme(stNote.strThemeId).strBackgroundColor);
}

QColor defaultCustomThemeText(const NoteData& stNote, const QColor& colorBackground)
{
    if (!stNote.strCustomTextColor.isEmpty())
    {
        return QColor(stNote.strCustomTextColor);
    }
    const qreal fLuminance = calculateColorLuminance(colorBackground);
    return fLuminance < 0.55 ? QColor("#F6F3EE") : QColor("#2F2A24");
}

QColor defaultCustomThemeAccent(const NoteData& stNote, const QColor& colorBackground)
{
    if (!stNote.strCustomAccentColor.isEmpty())
    {
        return QColor(stNote.strCustomAccentColor);
    }
    const qreal fLuminance = calculateColorLuminance(colorBackground);
    return mixColor(fLuminance < 0.55 ? QColor("#F1C85A") : QColor("#C58E22"), colorBackground, 0.18);
}

class BadgeIconWidget : public QWidget
{
public:
    explicit BadgeIconWidget(QWidget* pParent = nullptr)
        : QWidget(pParent)
    {
        setFixedSize(16, 18);
    }

    void setTheme(const QColor& colorAccent, const QColor& colorOutline)
    {
        m_colorAccent = colorAccent;
        m_colorOutline = colorOutline;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(Qt::NoPen);
        painter.setBrush(m_colorAccent);
        painter.drawRoundedRect(rect().adjusted(0, 1, -1, -1), 4.0, 4.0);

        painter.setBrush(QColor(255, 253, 244, 232));
        painter.setPen(QPen(m_colorOutline, 0.95));
        painter.drawRoundedRect(QRectF(3.8, 2.6, 7.3, 10.8), 1.6, 1.6);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(244, 207, 94, 220));
        painter.drawRect(QRectF(5.2, 4.5, 4.6, 1.3));
    }

private:
    QColor m_colorAccent = QColor("#D4AE4C");
    QColor m_colorOutline = QColor("#8F6C11");
};

class PaintedIconButton : public QToolButton
{
public:
    explicit PaintedIconButton(IconType enIconType, QWidget* pParent = nullptr)
        : QToolButton(pParent)
        , m_enIconType(enIconType)
    {
        setAutoRaise(true);
        setCursor(Qt::ArrowCursor);
        setFocusPolicy(Qt::NoFocus);
        setFixedSize(22, 22);
    }

    void setTheme(const QColor& colorNormal, const QColor& colorHover, const QColor& colorAccent)
    {
        m_colorNormal = colorNormal;
        m_colorHover = colorHover;
        m_colorAccent = colorAccent;
        update();
    }

    void setAccentActive(bool bActive)
    {
        m_bAccentActive = bActive;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        if (underMouse())
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(m_colorHover);
            painter.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 6.0, 6.0);
        }

        const QColor colorStroke = m_bAccentActive ? m_colorAccent : m_colorNormal;
        QPen pen(colorStroke, 1.45, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);

        painter.save();
        painter.translate(1.0, 1.0);

        switch (m_enIconType)
        {
        case IconType::Pin:
            painter.translate(width() / 2.0, height() / 2.0);
            painter.rotate(-18.0);
            painter.drawEllipse(QRectF(-2.0, -6.7, 4.0, 4.0));
            painter.drawLine(QPointF(0.0, -2.7), QPointF(0.0, 3.6));
            painter.drawLine(QPointF(-3.4, -1.4), QPointF(3.4, -1.4));
            painter.drawLine(QPointF(-1.3, 3.0), QPointF(0.0, 6.4));
            painter.drawLine(QPointF(1.3, 3.0), QPointF(0.0, 6.4));
            break;
        case IconType::Minimize:
            painter.drawLine(QPointF(7.0, 10.8), QPointF(14.8, 10.8));
            break;
        case IconType::Close:
            painter.drawLine(QPointF(7.6, 7.6), QPointF(13.8, 13.8));
            painter.drawLine(QPointF(13.8, 7.6), QPointF(7.6, 13.8));
            break;
        case IconType::Add:
            painter.drawLine(QPointF(10.8, 6.6), QPointF(10.8, 14.8));
            painter.drawLine(QPointF(6.6, 10.8), QPointF(14.8, 10.8));
            break;
        case IconType::Image:
            painter.drawRoundedRect(QRectF(3.8, 4.2, 13.2, 9.7), 1.8, 1.8);
            painter.drawEllipse(QPointF(14.5, 7.2), 1.0, 1.0);
            painter.drawLine(QPointF(5.8, 12.1), QPointF(9.3, 8.9));
            painter.drawLine(QPointF(9.3, 8.9), QPointF(11.2, 10.8));
            painter.drawLine(QPointF(11.2, 10.8), QPointF(15.0, 7.9));
            break;
        case IconType::Palette:
            painter.drawEllipse(QRectF(4.2, 4.2, 12.8, 12.8));
            painter.drawEllipse(QPointF(8.0, 8.2), 0.8, 0.8);
            painter.drawEllipse(QPointF(11.0, 7.0), 0.8, 0.8);
            painter.drawEllipse(QPointF(13.5, 9.0), 0.8, 0.8);
            painter.drawLine(QPointF(9.8, 14.6), QPointF(12.1, 14.6));
            break;
        case IconType::Recycle:
            painter.drawLine(QPointF(7.4, 7.0), QPointF(13.8, 7.0));
            painter.drawLine(QPointF(8.3, 7.0), QPointF(8.9, 14.0));
            painter.drawLine(QPointF(12.3, 7.0), QPointF(11.7, 14.0));
            painter.drawLine(QPointF(9.5, 7.0), QPointF(10.1, 14.0));
            painter.drawRoundedRect(QRectF(7.0, 6.8, 7.4, 8.6), 1.2, 1.2);
            painter.drawLine(QPointF(8.6, 5.3), QPointF(12.8, 5.3));
            painter.drawLine(QPointF(9.7, 4.1), QPointF(11.7, 4.1));
            break;
        case IconType::NoteBadge:
            break;
        }

        painter.restore();
    }

private:
    IconType m_enIconType;
    QColor m_colorNormal = QColor("#4B4B4B");
    QColor m_colorHover = QColor(0, 0, 0, 12);
    QColor m_colorAccent = QColor("#D4AE4C");
    bool m_bAccentActive = false;
};

class PaintedTextButton : public QToolButton
{
public:
    explicit PaintedTextButton(QWidget* pParent = nullptr)
        : QToolButton(pParent)
    {
        setAutoRaise(true);
        setCursor(Qt::ArrowCursor);
        setFocusPolicy(Qt::NoFocus);
        setFixedSize(24, 22);
    }

    void setTheme(const QColor& colorNormal, const QColor& colorHover)
    {
        m_colorNormal = colorNormal;
        m_colorHover = colorHover;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::TextAntialiasing, true);

        if (underMouse())
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(m_colorHover);
            painter.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 5.0, 5.0);
        }

        QFont fontButton(QStringLiteral("Microsoft YaHei UI"), 12);
        fontButton.setWeight(QFont::Medium);
        painter.setFont(fontButton);
        painter.setPen(m_colorNormal);
        painter.drawText(rect().adjusted(0, -1, 0, 0), Qt::AlignCenter, QStringLiteral("Aa"));
    }

private:
    QColor m_colorNormal = QColor("#8B8377");
    QColor m_colorHover = QColor(0, 0, 0, 8);
};

class PopupCardPanel : public QFrame
{
public:
    explicit PopupCardPanel(QWidget* pParent = nullptr)
        : QFrame(pParent)
    {
        setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
        setAttribute(Qt::WA_DeleteOnClose, true);
        setObjectName(QStringLiteral("popupCardPanel"));

        QGraphicsDropShadowEffect* pShadowEffect = new QGraphicsDropShadowEffect(this);
        pShadowEffect->setBlurRadius(28);
        pShadowEffect->setOffset(0, 10);
        pShadowEffect->setColor(QColor(27, 24, 20, 24));
        setGraphicsEffect(pShadowEffect);

        setStyleSheet(QString(
            "#popupCardPanel {"
            "background-color: rgba(248, 243, 234, 250);"
            "border: 1px solid rgba(122, 102, 67, 34);"
            "border-radius: 16px;"
            "}"
            "QLabel {"
            "background: transparent;"
            "border: none;"
            "font-family: 'Microsoft YaHei UI';"
            "color: #3B352E;"
            "}"
            "QPushButton {"
            "background: rgba(255, 251, 244, 210);"
            "border: 1px solid rgba(122, 102, 67, 22);"
            "border-radius: 10px;"
            "padding: 7px 10px;"
            "font-family: 'Microsoft YaHei UI';"
            "font-size: 12px;"
            "color: #3B352E;"
            "}"
            "QPushButton:hover {"
            "background: rgba(255, 248, 232, 236);"
            "}"
            "QPushButton:checked {"
            "background: rgba(214, 189, 126, 110);"
            "border: 1px solid rgba(186, 146, 59, 72);"
            "}"
        ));
    }
};

QPushButton* createPanelButton(const QString& strText, bool bCheckable = false)
{
    QPushButton* pButton = new QPushButton(strText);
    pButton->setCheckable(bCheckable);
    pButton->setCursor(Qt::PointingHandCursor);
    return pButton;
}

QPushButton* createThemePreviewButton(const ThemeDefinition& stTheme)
{
    QPushButton* pButton = new QPushButton(stTheme.strName);
    pButton->setCheckable(true);
    pButton->setCursor(Qt::PointingHandCursor);
    pButton->setMinimumSize(104, 72);
    pButton->setStyleSheet(QString(
        "QPushButton {"
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 %1, stop:1 %2);"
        "border: 1px solid rgba(122, 102, 67, 26);"
        "border-radius: 14px;"
        "padding: 12px;"
        "font-family: 'Microsoft YaHei UI';"
        "font-size: 12px;"
        "font-weight: 600;"
        "color: %3;"
        "text-align: left bottom;"
        "}"
        "QPushButton:checked {"
        "border: 2px solid rgba(186, 146, 59, 110);"
        "}"
    ).arg(
        colorToCss(mixColor(QColor(stTheme.strBackgroundColor), QColor("#FFFFFF"), 0.16)),
        colorToCss(mixColor(QColor(stTheme.strBackgroundColor), QColor("#DCC9A2"), 0.10)),
        stTheme.strTextColor
    ));
    return pButton;
}

void showPopupNearButton(QWidget* pPanel, QWidget* pButton)
{
    if (pPanel == nullptr || pButton == nullptr)
    {
        return;
    }

    pPanel->adjustSize();
    QPoint ptPopup = pButton->mapToGlobal(QPoint(pButton->width() - pPanel->width(), -pPanel->height() - 10));
    pPanel->move(ptPopup);
    pPanel->show();
}

class NoteEditor : public QTextEdit
{
public:
    explicit NoteEditor(QWidget* pParent = nullptr)
        : QTextEdit(pParent)
    {
        setFrameStyle(QFrame::NoFrame);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        setViewportMargins(0, 0, 0, 0);
        document()->setDocumentMargin(0.0);
    }

    void setPlaceholderTextValue(const QString& strPlaceholderText)
    {
        m_strPlaceholderText = strPlaceholderText;
        viewport()->update();
    }

    void setPlaceholderColor(const QColor& colorPlaceholder)
    {
        m_colorPlaceholder = colorPlaceholder;
        viewport()->update();
    }

protected:
    void inputMethodEvent(QInputMethodEvent* pEvent) override
    {
        m_strPreeditText = pEvent->preeditString();
        QTextEdit::inputMethodEvent(pEvent);
        viewport()->update();
    }

    void paintEvent(QPaintEvent* pEvent) override
    {
        QTextEdit::paintEvent(pEvent);

        const bool bHasCommittedText = !toPlainText().isEmpty();
        const bool bHasPreeditText = !m_strPreeditText.isEmpty();
        if (bHasCommittedText || bHasPreeditText)
        {
            return;
        }

        QPainter painter(viewport());
        painter.setRenderHint(QPainter::TextAntialiasing, true);
        painter.setPen(m_colorPlaceholder);
        painter.setFont(font());
        painter.drawText(QRectF(0.0, 6.0, viewport()->width() - 4.0, 28.0), m_strPlaceholderText);
    }

private:
    QString m_strPlaceholderText;
    QString m_strPreeditText;
    QColor m_colorPlaceholder = QColor("#B5AEA1");
};
}

NoteWindow::NoteWindow(NoteData stNote, NoteRepository* pNoteRepository, QWidget* pParent)
    : QWidget(pParent)
    , m_stNote(std::move(stNote))
    , m_pNoteRepository(pNoteRepository)
{
    if (m_stNote.m_nWindowWidth < 376)
    {
        m_stNote.m_nWindowWidth = 384;
    }

    if (m_stNote.m_nWindowHeight < 520)
    {
        m_stNote.m_nWindowHeight = 560;
    }

    initializeUi();
    applyTheme();
    updateWordCount();
    move(m_stNote.m_nWindowX, m_stNote.m_nWindowY);
    resize(m_stNote.m_nWindowWidth, m_stNote.m_nWindowHeight);
    const QRect rectCurrent = geometry();
    setWindowFlag(Qt::WindowStaysOnTopHint, m_stNote.m_bPinned);
    show();
    setGeometry(rectCurrent);
}

NoteData NoteWindow::getNoteData() const
{
    return m_stNote;
}

void NoteWindow::setAllowClose(bool bAllowClose)
{
    m_bAllowClose = bAllowClose;
}

void NoteWindow::retranslateUi()
{
    const bool bHadFontPanel = m_pFontPanel != nullptr;
    const bool bHadThemePanel = m_pThemePanel != nullptr;

    setWindowTitle(createTitleText());

    if (m_stNote.strTitle.isEmpty() || isDefaultNoteTitle(m_stNote.strTitle))
    {
        m_stNote.strTitle = defaultNoteTitle();
    }

    if (m_pTitleLabel != nullptr)
    {
        m_pTitleLabel->setText(m_stNote.strTitle.isEmpty() ? createTitleText() : m_stNote.strTitle);
    }

    if (m_pEditor != nullptr)
    {
        static_cast<NoteEditor*>(m_pEditor)->setPlaceholderTextValue(createPlaceholderText());
    }

    if (m_pPinButton != nullptr)
    {
        m_pPinButton->setToolTip(tr("置顶"));
    }
    if (m_pMinimizeButton != nullptr)
    {
        m_pMinimizeButton->setToolTip(tr("最小化"));
    }
    if (m_pCloseButton != nullptr)
    {
        m_pCloseButton->setToolTip(tr("关闭"));
    }
    if (m_pNewNoteButton != nullptr)
    {
        m_pNewNoteButton->setToolTip(tr("新建便签"));
    }
    if (m_pFontButton != nullptr)
    {
        m_pFontButton->setToolTip(tr("文字工具"));
    }
    if (m_pThemeButton != nullptr)
    {
        m_pThemeButton->setToolTip(tr("切换主题"));
    }
    if (m_pRecycleButton != nullptr)
    {
        m_pRecycleButton->setToolTip(tr("回收站与删除"));
    }
    if (m_pInsertImageButton != nullptr)
    {
        m_pInsertImageButton->setToolTip(tr("插入图片"));
    }

    updateWordCount();
    refreshFontPanelState();

    if (bHadFontPanel)
    {
        buildFontMenu();
        showPopupNearButton(m_pFontPanel, m_pFontButton);
    }

    if (bHadThemePanel)
    {
        buildThemeMenu();
        showPopupNearButton(m_pThemePanel, m_pThemeButton);
    }

    if (m_pRecycleMenu != nullptr)
    {
        buildRecycleMenu();
    }
}

void NoteWindow::closeEvent(QCloseEvent* pEvent)
{
    persistAndEmit();

    if (!m_bAllowClose)
    {
        emit sigCloseRequested();
        pEvent->ignore();
        return;
    }

    pEvent->accept();
}

void NoteWindow::moveEvent(QMoveEvent* pEvent)
{
    QWidget::moveEvent(pEvent);

    if (!isMinimized())
    {
        m_stNote.m_nWindowX = x();
        m_stNote.m_nWindowY = y();
        scheduleSave();
    }
}

void NoteWindow::resizeEvent(QResizeEvent* pEvent)
{
    QWidget::resizeEvent(pEvent);

    m_stNote.m_nWindowWidth = width();
    m_stNote.m_nWindowHeight = height();
    scheduleSave();
}

void NoteWindow::mousePressEvent(QMouseEvent* pEvent)
{
    if (pEvent->button() == Qt::LeftButton)
    {
        m_resizeEdges = detectResizeEdges(pEvent->pos());
        if (m_resizeEdges != Qt::Edges())
        {
            m_bResizing = true;
            m_ptResizeStartGlobal = pEvent->globalPos();
            m_rectResizeStartGeometry = geometry();
            pEvent->accept();
            return;
        }

        if (isPointInDragZone(pEvent->pos()))
        {
            m_bDragging = true;
            m_ptDragOffset = pEvent->globalPos() - frameGeometry().topLeft();
            pEvent->accept();
            return;
        }
    }

    QWidget::mousePressEvent(pEvent);
}

void NoteWindow::mouseMoveEvent(QMouseEvent* pEvent)
{
    if (m_bResizing)
    {
        resizeByMouse(pEvent->globalPos());
        pEvent->accept();
        return;
    }

    if (m_bDragging && (pEvent->buttons() & Qt::LeftButton))
    {
        move(pEvent->globalPos() - m_ptDragOffset);
        pEvent->accept();
        return;
    }

    updateCursorShape(pEvent->pos());
    QWidget::mouseMoveEvent(pEvent);
}

void NoteWindow::mouseReleaseEvent(QMouseEvent* pEvent)
{
    m_bDragging = false;
    m_bResizing = false;
    updateCursorShape(mapFromGlobal(QCursor::pos()));
    QWidget::mouseReleaseEvent(pEvent);
}

void NoteWindow::leaveEvent(QEvent* pEvent)
{
    if (!m_bDragging && !m_bResizing)
    {
        unsetCursor();
    }

    QWidget::leaveEvent(pEvent);
}

bool NoteWindow::eventFilter(QObject* pWatched, QEvent* pEvent)
{
    if (pWatched == m_pTitleBarWidget || pWatched == m_pTitleLabel || pWatched == m_pIconBadgeWidget)
    {
        if (pEvent->type() == QEvent::MouseButtonPress)
        {
            QMouseEvent* pMouseEvent = static_cast<QMouseEvent*>(pEvent);
            if (pMouseEvent->button() == Qt::LeftButton)
            {
                m_bDragging = true;
                m_ptDragOffset = pMouseEvent->globalPos() - frameGeometry().topLeft();
                return true;
            }
        }
        else if (pEvent->type() == QEvent::MouseMove)
        {
            QMouseEvent* pMouseEvent = static_cast<QMouseEvent*>(pEvent);
            if (m_bDragging && (pMouseEvent->buttons() & Qt::LeftButton))
            {
                move(pMouseEvent->globalPos() - m_ptDragOffset);
                return true;
            }
        }
        else if (pEvent->type() == QEvent::MouseButtonRelease)
        {
            m_bDragging = false;
            return true;
        }
    }
    else if (pWatched == m_pEditor && pEvent->type() == QEvent::KeyPress)
    {
        QKeyEvent* pKeyEvent = static_cast<QKeyEvent*>(pEvent);
        if (pKeyEvent->matches(QKeySequence::Paste))
        {
            if (pasteImageFromClipboard())
            {
                return true;
            }
        }
    }

    return QWidget::eventFilter(pWatched, pEvent);
}

void NoteWindow::onEditorContentChanged()
{
    m_stNote.strContentHtml = m_pEditor->document()->toHtml();
    m_stNote.strPlainText = m_pEditor->toPlainText();
    updateWordCount();
    scheduleSave();
}

void NoteWindow::onEditorFormatChanged()
{
    inheritFormatFromAdjacentBlockIfNeeded();
    refreshFontPanelState();
}

void NoteWindow::onSaveTimeout()
{
    persistAndEmit();
}

void NoteWindow::onTogglePinClicked()
{
    m_stNote.m_bPinned = !m_stNote.m_bPinned;
    const QRect rectCurrent = geometry();
    setWindowFlag(Qt::WindowStaysOnTopHint, m_stNote.m_bPinned);
    show();
    setGeometry(rectCurrent);
    applyTheme();
    scheduleSave();
}

void NoteWindow::onMinimizeClicked()
{
    showMinimized();
}

void NoteWindow::onCloseClicked()
{
    close();
}

void NoteWindow::onFontButtonClicked()
{
    closeTransientPanels();
    buildFontMenu();
    showPopupNearButton(m_pFontPanel, m_pFontButton);
}

void NoteWindow::onThemeButtonClicked()
{
    closeTransientPanels();
    buildThemeMenu();
    showPopupNearButton(m_pThemePanel, m_pThemeButton);
}

void NoteWindow::onRecycleButtonClicked()
{
    closeTransientPanels();
    buildRecycleMenu();
    m_pRecycleMenu->exec(m_pRecycleButton->mapToGlobal(QPoint(m_pRecycleButton->width() / 2, m_pRecycleButton->height())));
}

void NoteWindow::onInsertImageClicked()
{
    insertImage();
}

void NoteWindow::onNewNoteClicked()
{
    closeTransientPanels();
    emit sigCreateNoteRequested();
}

void NoteWindow::onRecycleBinClicked()
{
    closeTransientPanels();
    emit sigShowRecycleBinRequested();
}

void NoteWindow::onDeleteClicked()
{
    closeTransientPanels();
    if (QMessageBox::question(this, createDeleteTitle(), createDeleteMessage()) == QMessageBox::Yes)
    {
        persistAndEmit();
        emit sigMoveNoteToRecycleBinRequested(m_stNote.strId);
    }
}

void NoteWindow::initializeUi()
{
    setWindowTitle(createTitleText());
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setMouseTracking(true);
    setMinimumSize(340 + kShadowMargin * 2, 500 + kShadowMargin * 2);

    m_pSaveTimer = new QTimer(this);
    m_pSaveTimer->setSingleShot(true);
    m_pSaveTimer->setInterval(450);

    QVBoxLayout* pWindowLayout = new QVBoxLayout(this);
    pWindowLayout->setContentsMargins(14, 8, 14, 14);
    pWindowLayout->setSpacing(0);

    m_pCardWidget = new QWidget(this);
    m_pCardWidget->setObjectName(QStringLiteral("cardWidget"));
    pWindowLayout->addWidget(m_pCardWidget);

    QGraphicsDropShadowEffect* pShadowEffect = new QGraphicsDropShadowEffect(this);
    pShadowEffect->setBlurRadius(44);
    pShadowEffect->setOffset(0, 14);
    pShadowEffect->setColor(QColor(27, 24, 20, 28));
    m_pCardWidget->setGraphicsEffect(pShadowEffect);

    QVBoxLayout* pCardLayout = new QVBoxLayout(m_pCardWidget);
    pCardLayout->setContentsMargins(22, 10, 20, 16);
    pCardLayout->setSpacing(0);

    m_pTitleBarWidget = new QWidget(m_pCardWidget);
    m_pTitleBarWidget->setFixedHeight(kTitleBarHeight);
    m_pTitleBarWidget->installEventFilter(this);

    QHBoxLayout* pTitleLayout = new QHBoxLayout(m_pTitleBarWidget);
    pTitleLayout->setContentsMargins(0, 0, 0, 0);
    pTitleLayout->setSpacing(7);

    m_pIconBadgeWidget = new BadgeIconWidget(m_pTitleBarWidget);
    m_pIconBadgeWidget->setObjectName(QStringLiteral("iconBadge"));
    m_pIconBadgeWidget->installEventFilter(this);

    m_pTitleLabel = new QLabel(m_stNote.strTitle.isEmpty() ? createTitleText() : m_stNote.strTitle, m_pTitleBarWidget);
    m_pTitleLabel->installEventFilter(this);

    m_pPinButton = new PaintedIconButton(IconType::Pin, m_pTitleBarWidget);
    m_pMinimizeButton = new PaintedIconButton(IconType::Minimize, m_pTitleBarWidget);
    m_pCloseButton = new PaintedIconButton(IconType::Close, m_pTitleBarWidget);

    m_pPinButton->setToolTip(tr("置顶"));
    m_pMinimizeButton->setToolTip(tr("最小化"));
    m_pCloseButton->setToolTip(tr("关闭"));

    pTitleLayout->addWidget(m_pIconBadgeWidget);
    pTitleLayout->addWidget(m_pTitleLabel);
    pTitleLayout->addStretch();
    pTitleLayout->addWidget(m_pPinButton);
    pTitleLayout->addWidget(m_pMinimizeButton);
    pTitleLayout->addWidget(m_pCloseButton);

    m_pEditor = new NoteEditor(m_pCardWidget);
    m_pEditor->setAcceptRichText(true);
    static_cast<NoteEditor*>(m_pEditor)->setPlaceholderTextValue(createPlaceholderText());
    m_pEditor->setPlaceholderText(QString());
    m_pEditor->setMouseTracking(true);
    m_pEditor->installEventFilter(this);

    QFont editorFont(QStringLiteral("Microsoft YaHei UI"), 13);
    editorFont.setWeight(QFont::Normal);
    m_pEditor->setFont(editorFont);
    if (!m_stNote.strContentHtml.isEmpty())
    {
        m_pEditor->setHtml(m_stNote.strContentHtml);
    }

    QHBoxLayout* pBottomLayout = new QHBoxLayout();
    pBottomLayout->setContentsMargins(0, 2, 0, 0);
    pBottomLayout->setSpacing(0);

    m_pWordCountLabel = new QLabel(m_pCardWidget);
    m_pNewNoteButton = new PaintedIconButton(IconType::Add, m_pCardWidget);
    m_pFontButton = new PaintedTextButton(m_pCardWidget);
    m_pThemeButton = new PaintedIconButton(IconType::Palette, m_pCardWidget);
    m_pRecycleButton = new PaintedIconButton(IconType::Recycle, m_pCardWidget);
    m_pInsertImageButton = new PaintedIconButton(IconType::Image, m_pCardWidget);

    m_pNewNoteButton->setToolTip(tr("新建便签"));
    m_pFontButton->setToolTip(tr("文字工具"));
    m_pThemeButton->setToolTip(tr("切换主题"));
    m_pRecycleButton->setToolTip(tr("回收站与删除"));
    m_pInsertImageButton->setToolTip(tr("插入图片"));
    m_pNewNoteButton->setFixedSize(24, 22);
    m_pInsertImageButton->setFixedSize(24, 22);

    pBottomLayout->addWidget(m_pWordCountLabel);
    pBottomLayout->addStretch();
    pBottomLayout->addSpacing(6);
    pBottomLayout->addWidget(m_pNewNoteButton);
    pBottomLayout->addSpacing(6);
    pBottomLayout->addWidget(m_pFontButton);
    pBottomLayout->addSpacing(6);
    pBottomLayout->addWidget(m_pInsertImageButton);
    pBottomLayout->addSpacing(6);
    pBottomLayout->addWidget(m_pThemeButton);
    pBottomLayout->addSpacing(6);
    pBottomLayout->addWidget(m_pRecycleButton);

    pCardLayout->addSpacing(2);
    pCardLayout->addWidget(m_pTitleBarWidget);
    pCardLayout->addSpacing(12);
    pCardLayout->addWidget(m_pEditor, 1);
    pCardLayout->addSpacing(8);
    pCardLayout->addLayout(pBottomLayout);

    connect(m_pEditor, &QTextEdit::textChanged, this, &NoteWindow::onEditorContentChanged);
    connect(m_pEditor, &QTextEdit::cursorPositionChanged, this, &NoteWindow::onEditorFormatChanged);
    connect(m_pEditor, &QTextEdit::currentCharFormatChanged, this, [this](const QTextCharFormat&) {
        onEditorFormatChanged();
    });
    connect(m_pSaveTimer, &QTimer::timeout, this, &NoteWindow::onSaveTimeout);
    connect(m_pPinButton, &QToolButton::clicked, this, &NoteWindow::onTogglePinClicked);
    connect(m_pMinimizeButton, &QToolButton::clicked, this, &NoteWindow::onMinimizeClicked);
    connect(m_pCloseButton, &QToolButton::clicked, this, &NoteWindow::onCloseClicked);
    connect(m_pNewNoteButton, &QToolButton::clicked, this, &NoteWindow::onNewNoteClicked);
    connect(m_pFontButton, &QToolButton::clicked, this, &NoteWindow::onFontButtonClicked);
    connect(m_pThemeButton, &QToolButton::clicked, this, &NoteWindow::onThemeButtonClicked);
    connect(m_pRecycleButton, &QToolButton::clicked, this, &NoteWindow::onRecycleButtonClicked);
    connect(m_pInsertImageButton, &QToolButton::clicked, this, &NoteWindow::onInsertImageClicked);

    QShortcut* pDeleteShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+D")), this);
    connect(pDeleteShortcut, &QShortcut::activated, this, &NoteWindow::onDeleteClicked);

    QShortcut* pChecklistShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+C")), this);
    connect(pChecklistShortcut, &QShortcut::activated, this, &NoteWindow::insertChecklistTemplate);

    QShortcut* pListShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+L")), this);
    connect(pListShortcut, &QShortcut::activated, this, &NoteWindow::insertBulletListTemplate);
}

void NoteWindow::applyTheme()
{
    const ThemeDefinition stTheme = (m_stNote.strThemeId == QStringLiteral("custom"))
        ? buildCustomThemeDefinition(m_stNote)
        : ThemeManager::getTheme(m_stNote.strThemeId);

    setStyleSheet(buildWindowStyle());

    const QColor colorBackground = QColor(stTheme.strBackgroundColor);
    const QColor colorTopTint = mixColor(colorBackground, QColor("#FFFFFF"), 0.18);
    const QColor colorBottomTint = mixColor(colorBackground, QColor("#EDE2CB"), 0.12);
    const QColor colorBorder = mixColor(QColor(stTheme.strBorderColor), colorBackground, 0.30);

    m_pCardWidget->setStyleSheet(QString(
        "#cardWidget {"
        "background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 %1, stop:1 %2);"
        "border: 1px solid %3;"
        "border-radius: %4px;"
        "}"
    ).arg(
        colorToCss(colorTopTint),
        colorToCss(colorBottomTint),
        colorToCss(colorBorder),
        QString::number(kCornerRadius)
    ));

    BadgeIconWidget* pBadgeWidget = static_cast<BadgeIconWidget*>(m_pIconBadgeWidget);
    pBadgeWidget->setTheme(QColor(stTheme.strAccentColor), QColor("#7E6520"));

    m_pTitleLabel->setStyleSheet(QString(
        "QLabel {"
        "color: %1;"
        "font-family: 'Microsoft YaHei UI';"
        "font-size: 13px;"
        "font-weight: 700;"
        "background: transparent;"
        "border: none;"
        "}"
    ).arg(stTheme.strTextColor));

    m_pWordCountLabel->setStyleSheet(QString(
        "QLabel {"
        "color: %1;"
        "font-family: 'Microsoft YaHei UI';"
        "font-size: 11px;"
        "font-weight: 400;"
        "background: transparent;"
        "border: none;"
        "}"
    ).arg(stTheme.strMutedTextColor));

    static_cast<PaintedIconButton*>(m_pPinButton)->setTheme(
        QColor(stTheme.strTextColor),
        QColor(0, 0, 0, m_stNote.strThemeId == QStringLiteral("dark") ? 18 : 8),
        QColor(stTheme.strAccentColor)
    );
    static_cast<PaintedIconButton*>(m_pMinimizeButton)->setTheme(
        QColor(stTheme.strTextColor),
        QColor(0, 0, 0, m_stNote.strThemeId == QStringLiteral("dark") ? 18 : 8),
        QColor(stTheme.strAccentColor)
    );
    static_cast<PaintedIconButton*>(m_pCloseButton)->setTheme(
        QColor(stTheme.strTextColor),
        QColor(0, 0, 0, m_stNote.strThemeId == QStringLiteral("dark") ? 18 : 8),
        QColor(stTheme.strAccentColor)
    );
    static_cast<PaintedIconButton*>(m_pPinButton)->setAccentActive(m_stNote.m_bPinned);
    static_cast<PaintedIconButton*>(m_pNewNoteButton)->setTheme(
        QColor(stTheme.strMutedTextColor),
        QColor(0, 0, 0, m_stNote.strThemeId == QStringLiteral("dark") ? 18 : 8),
        QColor(stTheme.strAccentColor)
    );
    static_cast<PaintedIconButton*>(m_pThemeButton)->setTheme(
        QColor(stTheme.strMutedTextColor),
        QColor(0, 0, 0, m_stNote.strThemeId == QStringLiteral("dark") ? 18 : 8),
        QColor(stTheme.strAccentColor)
    );
    static_cast<PaintedIconButton*>(m_pRecycleButton)->setTheme(
        QColor(stTheme.strMutedTextColor),
        QColor(0, 0, 0, m_stNote.strThemeId == QStringLiteral("dark") ? 18 : 8),
        QColor(stTheme.strAccentColor)
    );
    static_cast<PaintedIconButton*>(m_pInsertImageButton)->setTheme(
        QColor(stTheme.strMutedTextColor),
        QColor(0, 0, 0, m_stNote.strThemeId == QStringLiteral("dark") ? 18 : 8),
        QColor(stTheme.strAccentColor)
    );

    static_cast<PaintedTextButton*>(m_pFontButton)->setTheme(
        QColor(stTheme.strMutedTextColor),
        QColor(0, 0, 0, m_stNote.strThemeId == QStringLiteral("dark") ? 18 : 8)
    );

    const QColor colorScrollTrack = mixColor(QColor(stTheme.strBackgroundColor), QColor(stTheme.strBorderColor), 0.42);
    const QColor colorScrollHandle = mixColor(QColor(stTheme.strMutedTextColor), QColor(stTheme.strBackgroundColor), 0.36);
    const QColor colorScrollHandleHover = mixColor(QColor(stTheme.strAccentColor), QColor(stTheme.strMutedTextColor), 0.32);
    const QColor colorScrollHandlePressed = mixColor(QColor(stTheme.strAccentColor), QColor("#6B5431"), 0.24);

    m_pEditor->setStyleSheet(QString(
        "QTextEdit {"
        "background: transparent;"
        "border: none;"
        "padding-top: 0px;"
        "padding-bottom: 2px;"
        "color: %1;"
        "font-family: 'Microsoft YaHei UI';"
        "font-size: 13px;"
        "selection-background-color: %2;"
        "selection-color: %3;"
        "}"
        "QScrollBar:vertical {"
        "background: transparent;"
        "width: 8px;"
        "margin: 6px 1px 6px 0;"
        "border: none;"
        "}"
        "QScrollBar::handle:vertical {"
        "background: %4;"
        "min-height: 40px;"
        "border-radius: 4px;"
        "}"
        "QScrollBar::handle:vertical:hover {"
        "background: %5;"
        "}"
        "QScrollBar::handle:vertical:pressed {"
        "background: %6;"
        "}"
        "QScrollBar::add-line:vertical,"
        "QScrollBar::sub-line:vertical {"
        "height: 0px;"
        "background: transparent;"
        "border: none;"
        "}"
        "QScrollBar::add-page:vertical,"
        "QScrollBar::sub-page:vertical {"
        "background: %7;"
        "border-radius: 4px;"
        "}"
    ).arg(
        stTheme.strTextColor,
        stTheme.strAccentColor,
        stTheme.strBackgroundColor,
        colorToCss(colorScrollHandle),
        colorToCss(colorScrollHandleHover),
        colorToCss(colorScrollHandlePressed),
        colorToCss(colorScrollTrack)
    ));
    static_cast<NoteEditor*>(m_pEditor)->setPlaceholderColor(QColor(stTheme.strMutedTextColor));

    m_pTitleLabel->setText(m_stNote.strTitle.isEmpty() ? createTitleText() : m_stNote.strTitle);
}

void NoteWindow::updateWordCount()
{
    QString strText = m_pEditor->toPlainText();
    strText.remove(QLatin1Char('\n'));
    strText.remove(QLatin1Char('\r'));
    strText.remove(QLatin1Char('\t'));
    m_pWordCountLabel->setText(createWordCountText(strText.size()));
}

void NoteWindow::scheduleSave()
{
    m_pSaveTimer->start();
}

void NoteWindow::insertChecklistTemplate()
{
    QTextCursor textCursor = m_pEditor->textCursor();
    textCursor.insertHtml(QStringLiteral("<p>%1</p>").arg(createChecklistText()));
    m_pEditor->setTextCursor(textCursor);
    onEditorContentChanged();
}

void NoteWindow::insertBulletListTemplate()
{
    QTextCursor textCursor = m_pEditor->textCursor();
    textCursor.insertHtml(QStringLiteral("<ul><li>%1</li></ul>").arg(createBulletItemText()));
    m_pEditor->setTextCursor(textCursor);
    onEditorContentChanged();
}

void NoteWindow::insertImage()
{
    if (m_pNoteRepository == nullptr)
    {
        return;
    }

    const QString strFilePath = QFileDialog::getOpenFileName(
        this,
        createSelectImageTitle(),
        QString(),
        createImageFilterText()
    );

    if (strFilePath.isEmpty())
    {
        return;
    }

    insertImageFromLocalPath(strFilePath);
}

void NoteWindow::insertImageFromLocalPath(const QString& strFilePath)
{
    if (m_pNoteRepository == nullptr || strFilePath.isEmpty())
    {
        return;
    }

    const QString strImportedFilePath = m_pNoteRepository->importImage(strFilePath, m_stNote.strId, calculateImageMaxWidth());

    if (strImportedFilePath.isEmpty())
    {
        QMessageBox::warning(this, createInsertFailedTitle(), createInsertFailedMessage());
        return;
    }

    QTextCursor textCursor = m_pEditor->textCursor();
    textCursor.insertHtml(QStringLiteral("<p><img src=\"%1\" /></p>").arg(QUrl::fromLocalFile(strImportedFilePath).toString()));
    m_pEditor->setTextCursor(textCursor);
    onEditorContentChanged();
}

void NoteWindow::applyFontPointSize(int nPointSize)
{
    QTextCharFormat textFormat;
    textFormat.setFontPointSize(nPointSize);
    m_pEditor->mergeCurrentCharFormat(textFormat);
    m_pEditor->setFocus();
    onEditorContentChanged();
}

void NoteWindow::applyBold(bool bEnabled)
{
    QTextCharFormat textFormat;
    textFormat.setFontWeight(bEnabled ? QFont::Bold : QFont::Normal);
    m_pEditor->mergeCurrentCharFormat(textFormat);
    m_pEditor->setFocus();
    onEditorContentChanged();
}

void NoteWindow::applyItalic(bool bEnabled)
{
    QTextCharFormat textFormat;
    textFormat.setFontItalic(bEnabled);
    m_pEditor->mergeCurrentCharFormat(textFormat);
    m_pEditor->setFocus();
    onEditorContentChanged();
}

void NoteWindow::applyUnderline(bool bEnabled)
{
    QTextCharFormat textFormat;
    textFormat.setFontUnderline(bEnabled);
    m_pEditor->mergeCurrentCharFormat(textFormat);
    m_pEditor->setFocus();
    onEditorContentChanged();
}

void NoteWindow::applyParagraphStyle(int nStyleLevel)
{
    QTextCursor textCursor = m_pEditor->textCursor();
    QTextBlockFormat blockFormat = textCursor.blockFormat();
    QTextCharFormat charFormat = textCursor.charFormat();

    if (nStyleLevel <= 0)
    {
        charFormat.setFontPointSize(13);
        charFormat.setFontWeight(QFont::Normal);
        blockFormat.setTopMargin(0);
        blockFormat.setBottomMargin(6);
    }
    else if (nStyleLevel == 1)
    {
        charFormat.setFontPointSize(20);
        charFormat.setFontWeight(QFont::Bold);
        blockFormat.setTopMargin(10);
        blockFormat.setBottomMargin(10);
    }
    else
    {
        charFormat.setFontPointSize(16);
        charFormat.setFontWeight(QFont::DemiBold);
        blockFormat.setTopMargin(8);
        blockFormat.setBottomMargin(8);
    }

    textCursor.mergeBlockFormat(blockFormat);
    textCursor.mergeCharFormat(charFormat);
    m_pEditor->setTextCursor(textCursor);
    m_pEditor->mergeCurrentCharFormat(charFormat);
    m_pEditor->setFocus();
    onEditorContentChanged();
}

void NoteWindow::applyTextAlignment(Qt::Alignment enAlignment)
{
    m_pEditor->setAlignment(enAlignment);
    m_pEditor->setFocus();
    onEditorContentChanged();
}

void NoteWindow::applyTextColor(const QColor& colorText)
{
    if (!colorText.isValid())
    {
        return;
    }

    QTextCharFormat textFormat;
    textFormat.setForeground(colorText);
    m_pEditor->mergeCurrentCharFormat(textFormat);
    m_pEditor->setFocus();
    onEditorContentChanged();
}

void NoteWindow::clearFormatting()
{
    QTextCursor textCursor = m_pEditor->textCursor();
    QTextCharFormat charFormat;
    charFormat.setFontPointSize(13);
    charFormat.setFontWeight(QFont::Normal);
    charFormat.setFontItalic(false);
    charFormat.setFontUnderline(false);

    QTextBlockFormat blockFormat;
    blockFormat.setAlignment(Qt::AlignLeft);
    blockFormat.setTopMargin(0);
    blockFormat.setBottomMargin(6);

    textCursor.mergeBlockFormat(blockFormat);
    textCursor.mergeCharFormat(charFormat);
    m_pEditor->setTextCursor(textCursor);
    m_pEditor->mergeCurrentCharFormat(charFormat);
    m_pEditor->setAlignment(Qt::AlignLeft);
    m_pEditor->setFocus();
    onEditorContentChanged();
}

void NoteWindow::chooseSystemFont()
{
    bool bOk = false;
    const QFont fontSelected = QFontDialog::getFont(&bOk, m_pEditor->currentFont(), this, tr("选择字体"));
    if (!bOk)
    {
        return;
    }

    QTextCharFormat textFormat;
    textFormat.setFont(fontSelected);
    m_pEditor->mergeCurrentCharFormat(textFormat);
    m_pEditor->setFocus();
    onEditorContentChanged();
}

void NoteWindow::chooseTextColor()
{
    const QColor colorSelected = QColorDialog::getColor(Qt::black, this, tr("选择文字颜色"));
    if (!colorSelected.isValid())
    {
        return;
    }

    applyTextColor(colorSelected);
}

void NoteWindow::chooseThemeColor()
{
    const QColor colorCurrent = defaultCustomThemeBackground(m_stNote);

    const QColor colorSelected = QColorDialog::getColor(colorCurrent, this, tr("选择便签主题色"));
    if (!colorSelected.isValid())
    {
        return;
    }

    const QColor colorText = defaultCustomThemeText(m_stNote, colorSelected);
    const QColor colorAccent = defaultCustomThemeAccent(m_stNote, colorSelected);
    applyCustomThemeColors(colorSelected, colorText, colorAccent);
    closeTransientPanels();
}

void NoteWindow::chooseThemeTextColor()
{
    const QColor colorBackground = defaultCustomThemeBackground(m_stNote);
    const QColor colorCurrent = defaultCustomThemeText(m_stNote, colorBackground);
    const QColor colorSelected = QColorDialog::getColor(colorCurrent, this, tr("选择主题文字颜色"));
    if (!colorSelected.isValid())
    {
        return;
    }

    const QColor colorAccent = defaultCustomThemeAccent(m_stNote, colorBackground);
    applyCustomThemeColors(colorBackground, colorSelected, colorAccent);
    closeTransientPanels();
}

void NoteWindow::chooseThemeAccentColor()
{
    const QColor colorBackground = defaultCustomThemeBackground(m_stNote);
    const QColor colorText = defaultCustomThemeText(m_stNote, colorBackground);
    const QColor colorCurrent = defaultCustomThemeAccent(m_stNote, colorBackground);
    const QColor colorSelected = QColorDialog::getColor(colorCurrent, this, tr("选择主题强调色"));
    if (!colorSelected.isValid())
    {
        return;
    }

    applyCustomThemeColors(colorBackground, colorText, colorSelected);
    closeTransientPanels();
}

void NoteWindow::resetCustomTheme()
{
    m_stNote.strCustomBackgroundColor.clear();
    m_stNote.strCustomTextColor.clear();
    m_stNote.strCustomMutedTextColor.clear();
    m_stNote.strCustomBorderColor.clear();
    m_stNote.strCustomAccentColor.clear();

    if (m_stNote.strThemeId == QStringLiteral("custom"))
    {
        m_stNote.strThemeId = QStringLiteral("warm");
    }

    applyTheme();
    scheduleSave();
    closeTransientPanels();
}

void NoteWindow::applyCustomThemeColors(const QColor& colorBackground, const QColor& colorText, const QColor& colorAccent)
{
    const qreal fLuminance = calculateColorLuminance(colorBackground);
    const QColor colorMuted = mixColor(colorText, colorBackground, fLuminance < 0.55 ? 0.48 : 0.62);
    const QColor colorBorder = mixColor(
        colorBackground,
        fLuminance < 0.55 ? QColor("#FFFFFF") : QColor("#544536"),
        fLuminance < 0.55 ? 0.24 : 0.18
    );

    m_stNote.strThemeId = QStringLiteral("custom");
    m_stNote.strCustomBackgroundColor = colorBackground.name();
    m_stNote.strCustomTextColor = colorText.name();
    m_stNote.strCustomMutedTextColor = colorMuted.name();
    m_stNote.strCustomBorderColor = colorBorder.name();
    m_stNote.strCustomAccentColor = colorAccent.name();

    applyTheme();
    scheduleSave();
}

void NoteWindow::buildFontMenu()
{
    if (m_pFontPanel != nullptr)
    {
        m_pFontPanel->close();
        m_pFontPanel = nullptr;
        m_pCurrentFontLabel = nullptr;
    }

    PopupCardPanel* pPanel = new PopupCardPanel();
    m_pFontPanel = pPanel;
    connect(pPanel, &QObject::destroyed, this, [this]() {
        m_pFontPanel = nullptr;
        m_pCurrentFontLabel = nullptr;
    });

    QVBoxLayout* pMainLayout = new QVBoxLayout(pPanel);
    pMainLayout->setContentsMargins(16, 16, 16, 16);
    pMainLayout->setSpacing(10);

    QLabel* pTitleLabel = new QLabel(tr("文字工具"), pPanel);
    pTitleLabel->setStyleSheet(QStringLiteral("font-size: 13px; font-weight: 700;"));
    pMainLayout->addWidget(pTitleLabel);

    QTextCharFormat currentFormat = m_pEditor->currentCharFormat();
    int nCurrentPointSize = static_cast<int>(currentFormat.fontPointSize());
    if (nCurrentPointSize <= 0)
    {
        nCurrentPointSize = m_pEditor->fontPointSize() > 0 ? static_cast<int>(m_pEditor->fontPointSize()) : 13;
    }

    QHBoxLayout* pStyleLayout = new QHBoxLayout();
    pStyleLayout->setContentsMargins(0, 0, 0, 0);
    pStyleLayout->setSpacing(8);

    QPushButton* pBoldButton = createPanelButton(tr("加粗"), true);
    QPushButton* pItalicButton = createPanelButton(tr("斜体"), true);
    QPushButton* pUnderlineButton = createPanelButton(tr("下划线"), true);
    pBoldButton->setChecked(currentFormat.fontWeight() >= QFont::Bold);
    pItalicButton->setChecked(currentFormat.fontItalic());
    pUnderlineButton->setChecked(currentFormat.fontUnderline());

    connect(pBoldButton, &QPushButton::toggled, this, [this](bool bChecked) {
        applyBold(bChecked);
    });
    connect(pItalicButton, &QPushButton::toggled, this, [this](bool bChecked) {
        applyItalic(bChecked);
    });
    connect(pUnderlineButton, &QPushButton::toggled, this, [this](bool bChecked) {
        applyUnderline(bChecked);
    });

    pStyleLayout->addWidget(pBoldButton);
    pStyleLayout->addWidget(pItalicButton);
    pBoldButton->setObjectName(QStringLiteral("fontBoldButton"));
    pItalicButton->setObjectName(QStringLiteral("fontItalicButton"));
    pUnderlineButton->setObjectName(QStringLiteral("fontUnderlineButton"));
    pStyleLayout->addWidget(pUnderlineButton);

    QLabel* pSizeTitle = new QLabel(tr("常用字号"), pPanel);
    pSizeTitle->setStyleSheet(QStringLiteral("font-size: 12px; color: #8A7F72;"));
    pMainLayout->addWidget(pSizeTitle);

    QGridLayout* pSizeLayout = new QGridLayout();
    pSizeLayout->setContentsMargins(0, 0, 0, 0);
    pSizeLayout->setHorizontalSpacing(8);
    pSizeLayout->setVerticalSpacing(8);
    QButtonGroup* pSizeGroup = new QButtonGroup(pPanel);
    pSizeGroup->setExclusive(true);
    const QVector<int> vecPointSizes = {12, 13, 14, 16, 18, 20};
    for (int i = 0; i < vecPointSizes.size(); i++)
    {
        const int nPointSize = vecPointSizes.at(i);
        QPushButton* pSizeButton = createPanelButton(QString::number(nPointSize), true);
        pSizeButton->setChecked(nCurrentPointSize == nPointSize);
        pSizeButton->setProperty("fontPointSize", nPointSize);
        pSizeGroup->addButton(pSizeButton);
        connect(pSizeButton, &QPushButton::clicked, this, [this, nPointSize]() {
            applyFontPointSize(nPointSize);
        });
        pSizeLayout->addWidget(pSizeButton, i / 3, i % 3);
    }
    pMainLayout->addLayout(pSizeLayout);

    QLabel* pSystemTitle = new QLabel(tr("更多文字样式"), pPanel);
    pSystemTitle->setStyleSheet(QStringLiteral("font-size: 12px; color: #8A7F72;"));
    pMainLayout->addWidget(pSystemTitle);

    m_pCurrentFontLabel = new QLabel(pPanel);
    m_pCurrentFontLabel->setWordWrap(true);
    m_pCurrentFontLabel->setStyleSheet(QStringLiteral("font-size: 12px; color: #6B6157;"));
    pMainLayout->addWidget(m_pCurrentFontLabel);

    QHBoxLayout* pSystemLayout = new QHBoxLayout();
    pSystemLayout->setContentsMargins(0, 0, 0, 0);
    pSystemLayout->setSpacing(8);
    QPushButton* pFontDialogButton = createPanelButton(tr("系统字体"));
    QPushButton* pColorDialogButton = createPanelButton(tr("文字颜色"));
    connect(pFontDialogButton, &QPushButton::clicked, this, [this]() {
        chooseSystemFont();
    });
    connect(pColorDialogButton, &QPushButton::clicked, this, [this]() {
        chooseTextColor();
    });
    pSystemLayout->addWidget(pFontDialogButton);
    pSystemLayout->addWidget(pColorDialogButton);
    pMainLayout->addLayout(pSystemLayout);

    QLabel* pParagraphTitle = new QLabel(tr("段落样式"), pPanel);
    pParagraphTitle->setStyleSheet(QStringLiteral("font-size: 12px; color: #8A7F72;"));
    pMainLayout->addWidget(pParagraphTitle);

    QHBoxLayout* pParagraphLayout = new QHBoxLayout();
    pParagraphLayout->setContentsMargins(0, 0, 0, 0);
    pParagraphLayout->setSpacing(8);
    QPushButton* pNormalButton = createPanelButton(tr("正文"));
    QPushButton* pTitle1Button = createPanelButton(tr("标题 1"));
    QPushButton* pTitle2Button = createPanelButton(tr("标题 2"));
    connect(pNormalButton, &QPushButton::clicked, this, [this]() {
        applyParagraphStyle(0);
    });
    connect(pTitle1Button, &QPushButton::clicked, this, [this]() {
        applyParagraphStyle(1);
    });
    connect(pTitle2Button, &QPushButton::clicked, this, [this]() {
        applyParagraphStyle(2);
    });
    pParagraphLayout->addWidget(pNormalButton);
    pParagraphLayout->addWidget(pTitle1Button);
    pParagraphLayout->addWidget(pTitle2Button);
    pMainLayout->addLayout(pParagraphLayout);

    QLabel* pAlignTitle = new QLabel(tr("对齐方式"), pPanel);
    pAlignTitle->setStyleSheet(QStringLiteral("font-size: 12px; color: #8A7F72;"));
    pMainLayout->addWidget(pAlignTitle);

    QHBoxLayout* pAlignLayout = new QHBoxLayout();
    pAlignLayout->setContentsMargins(0, 0, 0, 0);
    pAlignLayout->setSpacing(8);
    QPushButton* pAlignLeftButton = createPanelButton(tr("左对齐"));
    QPushButton* pAlignCenterButton = createPanelButton(tr("居中"));
    QPushButton* pAlignRightButton = createPanelButton(tr("右对齐"));
    connect(pAlignLeftButton, &QPushButton::clicked, this, [this]() {
        applyTextAlignment(Qt::AlignLeft);
    });
    connect(pAlignCenterButton, &QPushButton::clicked, this, [this]() {
        applyTextAlignment(Qt::AlignHCenter);
    });
    connect(pAlignRightButton, &QPushButton::clicked, this, [this]() {
        applyTextAlignment(Qt::AlignRight);
    });
    pAlignLayout->addWidget(pAlignLeftButton);
    pAlignLayout->addWidget(pAlignCenterButton);
    pAlignLayout->addWidget(pAlignRightButton);
    pMainLayout->addLayout(pAlignLayout);

    QLabel* pInsertTitle = new QLabel(tr("快速插入"), pPanel);
    pInsertTitle->setStyleSheet(QStringLiteral("font-size: 12px; color: #8A7F72;"));
    pMainLayout->addWidget(pInsertTitle);

    QHBoxLayout* pInsertLayout = new QHBoxLayout();
    pInsertLayout->setContentsMargins(0, 0, 0, 0);
    pInsertLayout->setSpacing(8);
    QPushButton* pChecklistButton = createPanelButton(tr("插入待办"));
    QPushButton* pListButton = createPanelButton(tr("插入列表"));
    connect(pChecklistButton, &QPushButton::clicked, this, [this]() {
        insertChecklistTemplate();
        closeTransientPanels();
    });
    connect(pListButton, &QPushButton::clicked, this, [this]() {
        insertBulletListTemplate();
        closeTransientPanels();
    });
    pInsertLayout->addWidget(pChecklistButton);
    pInsertLayout->addWidget(pListButton);
    pMainLayout->addLayout(pInsertLayout);

    QPushButton* pClearButton = createPanelButton(tr("清除格式"));
    connect(pClearButton, &QPushButton::clicked, this, [this]() {
        clearFormatting();
        closeTransientPanels();
    });
    pMainLayout->addWidget(pClearButton);

    refreshFontPanelState();
}

QString NoteWindow::getCurrentFontFamily() const
{
    QString strFontFamily = m_pEditor->currentCharFormat().fontFamily();
    if (strFontFamily.isEmpty())
    {
        strFontFamily = m_pEditor->currentFont().family();
    }

    if (strFontFamily.isEmpty())
    {
        strFontFamily = m_pEditor->font().family();
    }

    if (strFontFamily.isEmpty())
    {
        strFontFamily = tr("默认字体");
    }

    return strFontFamily;
}

void NoteWindow::inheritFormatFromAdjacentBlockIfNeeded()
{
    if (m_bSyncingInsertionFormat || m_pEditor == nullptr)
    {
        return;
    }

    QTextCursor textCursor = m_pEditor->textCursor();
    if (textCursor.hasSelection())
    {
        return;
    }

    const QTextBlock currentBlock = textCursor.block();
    if (!currentBlock.isValid() || !currentBlock.text().trimmed().isEmpty())
    {
        return;
    }

    const QTextCharFormat currentFormat = textCursor.charFormat();
    const bool bLooksLikeDefaultBody = getCurrentFontPointSize() <= 13
        && currentFormat.fontWeight() <= QFont::Normal
        && !currentFormat.fontItalic()
        && !currentFormat.fontUnderline();
    if (!bLooksLikeDefaultBody)
    {
        return;
    }

    QTextBlock referenceBlock;
    referenceBlock = currentBlock.next();
    while (referenceBlock.isValid() && referenceBlock.text().trimmed().isEmpty())
    {
        referenceBlock = referenceBlock.next();
    }

    if (!referenceBlock.isValid())
    {
        referenceBlock = currentBlock.previous();
        while (referenceBlock.isValid() && referenceBlock.text().trimmed().isEmpty())
        {
            referenceBlock = referenceBlock.previous();
        }
    }

    if (!referenceBlock.isValid())
    {
        return;
    }

    QTextCursor referenceCursor(m_pEditor->document());
    referenceCursor.setPosition(referenceBlock.position());
    QTextCharFormat referenceCharFormat = referenceCursor.charFormat();
    for (QTextBlock::iterator iter = referenceBlock.begin(); !iter.atEnd(); ++iter)
    {
        const QTextFragment fragment = iter.fragment();
        if (!fragment.isValid())
        {
            continue;
        }

        if (fragment.text().trimmed().isEmpty())
        {
            continue;
        }

        referenceCharFormat = fragment.charFormat();
        break;
    }

    const QTextBlockFormat referenceBlockFormat = referenceCursor.blockFormat();

    m_bSyncingInsertionFormat = true;
    textCursor.mergeBlockFormat(referenceBlockFormat);
    textCursor.mergeCharFormat(referenceCharFormat);
    m_pEditor->setTextCursor(textCursor);
    m_pEditor->mergeCurrentCharFormat(referenceCharFormat);
    m_bSyncingInsertionFormat = false;
}

int NoteWindow::getCurrentFontPointSize() const
{
    qreal fPointSize = m_pEditor->currentCharFormat().fontPointSize();
    if (fPointSize <= 0)
    {
        fPointSize = m_pEditor->fontPointSize();
    }

    if (fPointSize <= 0)
    {
        fPointSize = m_pEditor->currentFont().pointSizeF();
    }

    if (fPointSize <= 0)
    {
        fPointSize = m_pEditor->font().pointSizeF();
    }

    if (fPointSize <= 0)
    {
        return 13;
    }

    return static_cast<int>(fPointSize);
}

void NoteWindow::refreshFontPanelState()
{
    if (m_pFontPanel == nullptr || m_pEditor == nullptr)
    {
        return;
    }

    const QTextCharFormat currentFormat = m_pEditor->currentCharFormat();
    const int nCurrentPointSize = getCurrentFontPointSize();
    if (m_pCurrentFontLabel != nullptr)
    {
        m_pCurrentFontLabel->setText(
            tr("当前字体：%1 / %2 pt").arg(getCurrentFontFamily()).arg(nCurrentPointSize)
        );
    }

    const auto updateToggleButton = [this](const QString& strObjectName, bool bChecked) {
        QPushButton* pButton = m_pFontPanel->findChild<QPushButton*>(strObjectName);
        if (pButton == nullptr)
        {
            return;
        }

        const QSignalBlocker signalBlocker(pButton);
        pButton->setChecked(bChecked);
    };

    updateToggleButton(QStringLiteral("fontBoldButton"), currentFormat.fontWeight() >= QFont::Bold);
    updateToggleButton(QStringLiteral("fontItalicButton"), currentFormat.fontItalic());
    updateToggleButton(QStringLiteral("fontUnderlineButton"), currentFormat.fontUnderline());

    const QList<QPushButton*> listButtons = m_pFontPanel->findChildren<QPushButton*>();
    for (QPushButton* pButton : listButtons)
    {
        if (!pButton->property("fontPointSize").isValid())
        {
            continue;
        }

        const QSignalBlocker signalBlocker(pButton);
        pButton->setChecked(pButton->property("fontPointSize").toInt() == nCurrentPointSize);
    }
}

void NoteWindow::buildThemeMenu()
{
    if (m_pThemePanel != nullptr)
    {
        m_pThemePanel->close();
        m_pThemePanel = nullptr;
    }

    PopupCardPanel* pPanel = new PopupCardPanel();
    m_pThemePanel = pPanel;
    connect(pPanel, &QObject::destroyed, this, [this]() {
        m_pThemePanel = nullptr;
    });

    QVBoxLayout* pMainLayout = new QVBoxLayout(pPanel);
    pMainLayout->setContentsMargins(16, 16, 16, 16);
    pMainLayout->setSpacing(10);

    QLabel* pTitleLabel = new QLabel(tr("主题配色"), pPanel);
    pTitleLabel->setStyleSheet(QStringLiteral("font-size: 13px; font-weight: 700;"));
    pMainLayout->addWidget(pTitleLabel);

    QLabel* pHintLabel = new QLabel(tr("可选预设主题，或在下方通过系统颜色弹窗调整自定义主题"), pPanel);
    pHintLabel->setWordWrap(true);
    pHintLabel->setStyleSheet(QStringLiteral("font-size: 12px; color: #8A7F72;"));
    pMainLayout->addWidget(pHintLabel);

    QGridLayout* pGridLayout = new QGridLayout();
    pGridLayout->setContentsMargins(0, 0, 0, 0);
    pGridLayout->setHorizontalSpacing(8);
    pGridLayout->setVerticalSpacing(8);

    QVector<ThemeDefinition> vecThemes = ThemeManager::getThemes();
    const bool bHasCustomTheme = !m_stNote.strCustomBackgroundColor.isEmpty();
    if (bHasCustomTheme)
    {
        ThemeDefinition stCustomTheme = buildCustomThemeDefinition(m_stNote);
        stCustomTheme.strName = (m_stNote.strThemeId == QStringLiteral("custom"))
            ? tr("自定义（使用中）")
            : tr("自定义");
        vecThemes.prepend(stCustomTheme);
    }

    for (int i = 0; i < vecThemes.size(); i++)
    {
        const ThemeDefinition stTheme = vecThemes.at(i);
        QPushButton* pThemeItem = createThemePreviewButton(stTheme);
        pThemeItem->setChecked(m_stNote.strThemeId == stTheme.strId);
        connect(pThemeItem, &QPushButton::clicked, this, [this, stTheme]() {
            m_stNote.strThemeId = stTheme.strId;
            applyTheme();
            scheduleSave();
            closeTransientPanels();
        });
        pGridLayout->addWidget(pThemeItem, i / 2, i % 2);
    }
    pMainLayout->addLayout(pGridLayout);

    QLabel* pCustomTitleLabel = new QLabel(tr("高级自定义"), pPanel);
    pCustomTitleLabel->setStyleSheet(QStringLiteral("font-size: 12px; color: #8A7F72;"));
    pMainLayout->addWidget(pCustomTitleLabel);

    QHBoxLayout* pCustomLayout = new QHBoxLayout();
    pCustomLayout->setContentsMargins(0, 0, 0, 0);
    pCustomLayout->setSpacing(8);

    QPushButton* pBackgroundButton = createPanelButton(tr("背景色"));
    QPushButton* pTextButton = createPanelButton(tr("文字色"));
    QPushButton* pAccentButton = createPanelButton(tr("强调色"));

    connect(pBackgroundButton, &QPushButton::clicked, this, [this]() {
        chooseThemeColor();
    });
    connect(pTextButton, &QPushButton::clicked, this, [this]() {
        chooseThemeTextColor();
    });
    connect(pAccentButton, &QPushButton::clicked, this, [this]() {
        chooseThemeAccentColor();
    });

    pCustomLayout->addWidget(pBackgroundButton);
    pCustomLayout->addWidget(pTextButton);
    pCustomLayout->addWidget(pAccentButton);
    pMainLayout->addLayout(pCustomLayout);

    QPushButton* pResetButton = createPanelButton(tr("重置为预设主题"));
    pResetButton->setEnabled(bHasCustomTheme);
    connect(pResetButton, &QPushButton::clicked, this, [this]() {
        resetCustomTheme();
    });
    pMainLayout->addWidget(pResetButton);
}

void NoteWindow::buildRecycleMenu()
{
    if (m_pRecycleMenu != nullptr)
    {
        delete m_pRecycleMenu;
    }

    m_pRecycleMenu = new QMenu(this);
    m_pRecycleMenu->setStyleSheet(QString(
        "QMenu {"
        "background-color: rgba(255, 255, 255, 246);"
        "border: 1px solid rgba(0, 0, 0, 18);"
        "padding: 8px 6px;"
        "border-radius: 12px;"
        "}"
        "QMenu::item {"
        "padding: 8px 18px;"
        "border-radius: 8px;"
        "}"
        "QMenu::item:selected {"
        "background-color: rgba(0, 0, 0, 12);"
        "}"
    ));

    QAction* pOpenRecycleAction = m_pRecycleMenu->addAction(tr("打开回收站"));
    QAction* pDeleteAction = m_pRecycleMenu->addAction(tr("移动到回收站"));

    connect(pOpenRecycleAction, &QAction::triggered, this, &NoteWindow::onRecycleBinClicked);
    connect(pDeleteAction, &QAction::triggered, this, &NoteWindow::onDeleteClicked);
}

void NoteWindow::closeTransientPanels()
{
    if (m_pFontPanel != nullptr)
    {
        m_pFontPanel->close();
        m_pFontPanel = nullptr;
    }

    if (m_pThemePanel != nullptr)
    {
        m_pThemePanel->close();
        m_pThemePanel = nullptr;
    }
}

bool NoteWindow::pasteImageFromClipboard()
{
    if (m_pNoteRepository == nullptr)
    {
        return false;
    }

    const QClipboard* pClipboard = QApplication::clipboard();
    const QMimeData* pMimeData = pClipboard != nullptr ? pClipboard->mimeData() : nullptr;
    if (pMimeData == nullptr)
    {
        return false;
    }

    if (pMimeData->hasImage())
    {
        const QImage imageClipboard = qvariant_cast<QImage>(pMimeData->imageData());
        if (imageClipboard.isNull())
        {
            return false;
        }

        const QString strImportedFilePath = m_pNoteRepository->importImage(imageClipboard, m_stNote.strId, calculateImageMaxWidth());
        if (strImportedFilePath.isEmpty())
        {
            QMessageBox::warning(this, createInsertFailedTitle(), createInsertFailedMessage());
            return true;
        }

        QTextCursor textCursor = m_pEditor->textCursor();
        textCursor.insertHtml(QStringLiteral("<p><img src=\"%1\" /></p>").arg(QUrl::fromLocalFile(strImportedFilePath).toString()));
        m_pEditor->setTextCursor(textCursor);
        onEditorContentChanged();
        return true;
    }

    if (pMimeData->hasUrls() && !pMimeData->urls().isEmpty())
    {
        const QUrl urlFirst = pMimeData->urls().first();
        if (urlFirst.isLocalFile())
        {
            insertImageFromLocalPath(urlFirst.toLocalFile());
            return true;
        }
    }

    return false;
}

void NoteWindow::persistAndEmit()
{
    m_stNote.strContentHtml = m_pEditor->document()->toHtml();
    m_stNote.strPlainText = m_pEditor->toPlainText();
    m_stNote.m_nWindowX = x();
    m_stNote.m_nWindowY = y();
    m_stNote.m_nWindowWidth = width();
    m_stNote.m_nWindowHeight = height();
    m_stNote.m_nUpdatedAt = currentTimestampMs();
    emit sigNoteChanged(m_stNote);
}

QString NoteWindow::buildWindowStyle() const
{
    return QString(
        "NoteWindow {"
        "background: transparent;"
        "}"
    );
}

QString NoteWindow::buildTitleButtonStyle() const
{
    return QString();
}

QString NoteWindow::buildBottomButtonStyle() const
{
    return QString();
}

int NoteWindow::calculateImageMaxWidth() const
{
    return qMax(180, m_pEditor->viewport()->width() - 28);
}

QRect NoteWindow::getTitleBarRect() const
{
    if (m_pCardWidget == nullptr || m_pTitleBarWidget == nullptr)
    {
        return QRect();
    }

    const QPoint ptTopLeft = m_pTitleBarWidget->mapTo(this, QPoint(0, 0));
    return QRect(ptTopLeft, m_pTitleBarWidget->size());
}

Qt::Edges NoteWindow::detectResizeEdges(const QPoint& ptPos) const
{
    Qt::Edges edges;
    if (ptPos.x() <= kResizeBorder)
    {
        edges |= Qt::LeftEdge;
    }
    if (ptPos.x() >= width() - kResizeBorder)
    {
        edges |= Qt::RightEdge;
    }
    if (ptPos.y() <= kResizeBorder)
    {
        edges |= Qt::TopEdge;
    }
    if (ptPos.y() >= height() - kResizeBorder)
    {
        edges |= Qt::BottomEdge;
    }

    return edges;
}

void NoteWindow::updateCursorShape(const QPoint& ptPos)
{
    const Qt::Edges edges = detectResizeEdges(ptPos);
    if ((edges.testFlag(Qt::LeftEdge) && edges.testFlag(Qt::TopEdge))
        || (edges.testFlag(Qt::RightEdge) && edges.testFlag(Qt::BottomEdge)))
    {
        setCursor(Qt::SizeFDiagCursor);
        return;
    }

    if ((edges.testFlag(Qt::RightEdge) && edges.testFlag(Qt::TopEdge))
        || (edges.testFlag(Qt::LeftEdge) && edges.testFlag(Qt::BottomEdge)))
    {
        setCursor(Qt::SizeBDiagCursor);
        return;
    }

    if (edges.testFlag(Qt::LeftEdge) || edges.testFlag(Qt::RightEdge))
    {
        setCursor(Qt::SizeHorCursor);
        return;
    }

    if (edges.testFlag(Qt::TopEdge) || edges.testFlag(Qt::BottomEdge))
    {
        setCursor(Qt::SizeVerCursor);
        return;
    }

    unsetCursor();
}

void NoteWindow::resizeByMouse(const QPoint& ptGlobalPos)
{
    QRect rectNew = m_rectResizeStartGeometry;
    const QPoint ptDelta = ptGlobalPos - m_ptResizeStartGlobal;

    if (m_resizeEdges.testFlag(Qt::LeftEdge))
    {
        rectNew.setLeft(rectNew.left() + ptDelta.x());
    }
    if (m_resizeEdges.testFlag(Qt::RightEdge))
    {
        rectNew.setRight(rectNew.right() + ptDelta.x());
    }
    if (m_resizeEdges.testFlag(Qt::TopEdge))
    {
        rectNew.setTop(rectNew.top() + ptDelta.y());
    }
    if (m_resizeEdges.testFlag(Qt::BottomEdge))
    {
        rectNew.setBottom(rectNew.bottom() + ptDelta.y());
    }

    if (rectNew.width() < minimumWidth())
    {
        if (m_resizeEdges.testFlag(Qt::LeftEdge))
        {
            rectNew.setLeft(rectNew.right() - minimumWidth() + 1);
        }
        else
        {
            rectNew.setRight(rectNew.left() + minimumWidth() - 1);
        }
    }

    if (rectNew.height() < minimumHeight())
    {
        if (m_resizeEdges.testFlag(Qt::TopEdge))
        {
            rectNew.setTop(rectNew.bottom() - minimumHeight() + 1);
        }
        else
        {
            rectNew.setBottom(rectNew.top() + minimumHeight() - 1);
        }
    }

    setGeometry(rectNew);
}

bool NoteWindow::isPointInDragZone(const QPoint& ptPos) const
{
    if (!getTitleBarRect().contains(ptPos))
    {
        return false;
    }

    const QList<QToolButton*> listButtons = {
        m_pPinButton,
        m_pMinimizeButton,
        m_pCloseButton
    };

    for (QToolButton* pButton : listButtons)
    {
        if (pButton != nullptr)
        {
            const QRect rectButton = QRect(pButton->mapTo(this, QPoint(0, 0)), pButton->size());
            if (rectButton.contains(ptPos))
            {
                return false;
            }
        }
    }

    return true;
}
