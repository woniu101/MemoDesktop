#include "RecycleBinDialog.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMouseEvent>
#include <QPushButton>
#include <QVBoxLayout>

RecycleBinDialog::RecycleBinDialog(QWidget* pParent)
    : QDialog(pParent)
{
    setWindowTitle(tr("回收站"));
    resize(500, 420);
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground, true);

    QVBoxLayout* pWindowLayout = new QVBoxLayout(this);
    pWindowLayout->setContentsMargins(18, 18, 18, 18);
    pWindowLayout->setSpacing(0);

    m_pCardWidget = new QWidget(this);
    m_pCardWidget->setObjectName(QStringLiteral("recycleCard"));
    pWindowLayout->addWidget(m_pCardWidget);

    QGraphicsDropShadowEffect* pShadowEffect = new QGraphicsDropShadowEffect(this);
    pShadowEffect->setBlurRadius(42);
    pShadowEffect->setOffset(0, 14);
    pShadowEffect->setColor(QColor(27, 24, 20, 28));
    m_pCardWidget->setGraphicsEffect(pShadowEffect);

    QVBoxLayout* pCardLayout = new QVBoxLayout(m_pCardWidget);
    pCardLayout->setContentsMargins(24, 22, 24, 20);
    pCardLayout->setSpacing(0);

    m_pHeaderWidget = new QWidget(m_pCardWidget);
    m_pHeaderWidget->installEventFilter(this);

    QHBoxLayout* pHeaderLayout = new QHBoxLayout(m_pHeaderWidget);
    pHeaderLayout->setContentsMargins(0, 0, 0, 0);
    pHeaderLayout->setSpacing(10);

    m_pTitleLabel = new QLabel(tr("回收站"), m_pHeaderWidget);
    m_pHintLabel = new QLabel(tr("可恢复已删除的便签，或永久删除"), m_pCardWidget);
    m_pCloseButton = new QPushButton(tr("关闭"), m_pHeaderWidget);
    m_pTitleLabel->installEventFilter(this);

    pHeaderLayout->addWidget(m_pTitleLabel);
    pHeaderLayout->addStretch();
    pHeaderLayout->addWidget(m_pCloseButton);

    m_pNoteListWidget = new QListWidget(m_pCardWidget);
    m_pEmptyLabel = new QLabel(tr("回收站暂无便签"), m_pCardWidget);
    m_pEmptyLabel->setAlignment(Qt::AlignCenter);

    m_pRestoreButton = new QPushButton(tr("恢复"), m_pCardWidget);
    m_pDeleteButton = new QPushButton(tr("永久删除"), m_pCardWidget);

    QHBoxLayout* pButtonLayout = new QHBoxLayout();
    pButtonLayout->setContentsMargins(0, 0, 0, 0);
    pButtonLayout->setSpacing(10);
    pButtonLayout->addStretch();
    pButtonLayout->addWidget(m_pRestoreButton);
    pButtonLayout->addWidget(m_pDeleteButton);

    pCardLayout->addWidget(m_pHeaderWidget);
    pCardLayout->addSpacing(6);
    pCardLayout->addWidget(m_pHintLabel);
    pCardLayout->addSpacing(18);
    pCardLayout->addWidget(m_pNoteListWidget, 1);
    pCardLayout->addWidget(m_pEmptyLabel, 1);
    pCardLayout->addSpacing(16);
    pCardLayout->addLayout(pButtonLayout);

    setStyleSheet(QString(
        "QDialog { background: transparent; }"
        "#recycleCard {"
        "background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #F6F0E6, stop:1 #EFE6D4);"
        "border: 1px solid rgba(122, 102, 67, 38);"
        "border-radius: 20px;"
        "}"
        "QLabel { background: transparent; border: none; }"
        "QListWidget {"
        "background: rgba(255, 252, 245, 160);"
        "border: 1px solid rgba(122, 102, 67, 28);"
        "border-radius: 16px;"
        "padding: 8px;"
        "font-family: 'Microsoft YaHei UI';"
        "font-size: 12px;"
        "color: #37332E;"
        "outline: none;"
        "}"
        "QListWidget::item {"
        "background: rgba(255, 255, 255, 96);"
        "border: 1px solid rgba(122, 102, 67, 18);"
        "border-radius: 12px;"
        "padding: 12px 14px;"
        "margin: 6px 0px;"
        "}"
        "QListWidget::item:selected {"
        "background: rgba(214, 189, 126, 96);"
        "border: 1px solid rgba(186, 146, 59, 72);"
        "color: #2E2820;"
        "}"
        "QPushButton {"
        "min-width: 84px;"
        "padding: 8px 16px;"
        "border-radius: 10px;"
        "border: 1px solid rgba(122, 102, 67, 28);"
        "background: rgba(255, 251, 244, 210);"
        "font-family: 'Microsoft YaHei UI';"
        "font-size: 12px;"
        "color: #37332E;"
        "}"
        "QPushButton:hover { background: rgba(255, 248, 232, 230); }"
        "QPushButton:disabled { color: rgba(55, 51, 46, 120); }"
    ));

    m_pTitleLabel->setStyleSheet(QStringLiteral(
        "font-family: 'Microsoft YaHei UI';"
        "font-size: 16px;"
        "font-weight: 700;"
        "color: #2E2820;"
    ));
    m_pHintLabel->setStyleSheet(QStringLiteral(
        "font-family: 'Microsoft YaHei UI';"
        "font-size: 12px;"
        "color: #8A7F72;"
    ));
    m_pEmptyLabel->setStyleSheet(QStringLiteral(
        "font-family: 'Microsoft YaHei UI';"
        "font-size: 13px;"
        "color: #9A9186;"
    ));

    connect(m_pRestoreButton, &QPushButton::clicked, this, &RecycleBinDialog::onRestoreClicked);
    connect(m_pDeleteButton, &QPushButton::clicked, this, &RecycleBinDialog::onDeleteClicked);
    connect(m_pCloseButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_pNoteListWidget, &QListWidget::itemSelectionChanged, this, &RecycleBinDialog::onSelectionChanged);
    connect(m_pNoteListWidget, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*) {
        onItemDoubleClicked();
    });

    onSelectionChanged();
    updateEmptyState();
}

void RecycleBinDialog::retranslateUi()
{
    setWindowTitle(tr("回收站"));

    if (m_pTitleLabel != nullptr)
    {
        m_pTitleLabel->setText(tr("回收站"));
    }
    if (m_pHintLabel != nullptr)
    {
        m_pHintLabel->setText(tr("可恢复已删除的便签，或永久删除"));
    }
    if (m_pCloseButton != nullptr)
    {
        m_pCloseButton->setText(tr("关闭"));
    }
    if (m_pEmptyLabel != nullptr)
    {
        m_pEmptyLabel->setText(tr("回收站暂无便签"));
    }
    if (m_pRestoreButton != nullptr)
    {
        m_pRestoreButton->setText(tr("恢复"));
    }
    if (m_pDeleteButton != nullptr)
    {
        m_pDeleteButton->setText(tr("永久删除"));
    }
}

bool RecycleBinDialog::eventFilter(QObject* pWatched, QEvent* pEvent)
{
    if (pWatched == m_pHeaderWidget || pWatched == m_pTitleLabel)
    {
        if (pEvent->type() == QEvent::MouseButtonPress)
        {
            QMouseEvent* pMouseEvent = static_cast<QMouseEvent*>(pEvent);
            if (pMouseEvent->button() == Qt::LeftButton && isPointInDragZone(mapFromGlobal(pMouseEvent->globalPos())))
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

    return QDialog::eventFilter(pWatched, pEvent);
}

void RecycleBinDialog::refreshNotes(const NoteDataList& vecNotes)
{
    m_pNoteListWidget->clear();

    for (const NoteData& stNote : vecNotes)
    {
        const QString strPreview = stNote.strPlainText.left(30).replace(QLatin1Char('\n'), QLatin1Char(' '));
        const QString strDeletedTime = stNote.m_nDeletedAt > 0
            ? QDateTime::fromMSecsSinceEpoch(stNote.m_nDeletedAt).toString(QStringLiteral("yyyy-MM-dd hh:mm"))
            : QStringLiteral("--");

        QListWidgetItem* pItem = new QListWidgetItem(
            tr("%1\n删除时间：%2\n预览：%3")
                .arg(stNote.strTitle.isEmpty() ? tr("备忘录") : stNote.strTitle)
                .arg(strDeletedTime)
                .arg(strPreview.isEmpty() ? tr("空内容") : strPreview),
            m_pNoteListWidget
        );
        pItem->setData(Qt::UserRole, stNote.strId);
    }

    if (m_pNoteListWidget->count() > 0)
    {
        m_pNoteListWidget->setCurrentRow(0);
    }

    onSelectionChanged();
    updateEmptyState();
}

void RecycleBinDialog::onRestoreClicked()
{
    const QString strNoteId = getSelectedNoteId();
    if (!strNoteId.isEmpty())
    {
        emit sigRestoreRequested(strNoteId);
    }
}

void RecycleBinDialog::onDeleteClicked()
{
    const QString strNoteId = getSelectedNoteId();
    if (!strNoteId.isEmpty())
    {
        emit sigDeleteRequested(strNoteId);
    }
}

void RecycleBinDialog::onSelectionChanged()
{
    const bool bHasSelection = !getSelectedNoteId().isEmpty();
    m_pRestoreButton->setEnabled(bHasSelection);
    m_pDeleteButton->setEnabled(bHasSelection);
}

void RecycleBinDialog::onItemDoubleClicked()
{
    onRestoreClicked();
}

void RecycleBinDialog::updateEmptyState()
{
    const bool bHasNotes = m_pNoteListWidget->count() > 0;
    m_pNoteListWidget->setVisible(bHasNotes);
    m_pEmptyLabel->setVisible(!bHasNotes);
}

bool RecycleBinDialog::isPointInDragZone(const QPoint& ptPos) const
{
    if (m_pHeaderWidget == nullptr)
    {
        return false;
    }

    const QRect rectHeader = QRect(m_pHeaderWidget->mapTo(this, QPoint(0, 0)), m_pHeaderWidget->size());
    if (!rectHeader.contains(ptPos))
    {
        return false;
    }

    if (m_pCloseButton != nullptr)
    {
        const QRect rectCloseButton = QRect(m_pCloseButton->mapTo(this, QPoint(0, 0)), m_pCloseButton->size());
        if (rectCloseButton.contains(ptPos))
        {
            return false;
        }
    }

    return true;
}

QString RecycleBinDialog::getSelectedNoteId() const
{
    const QListWidgetItem* pItem = m_pNoteListWidget->currentItem();
    if (pItem == nullptr)
    {
        return QString();
    }

    return pItem->data(Qt::UserRole).toString();
}
