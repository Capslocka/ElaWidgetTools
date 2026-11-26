#include "ElaText.h"

#include <QContextMenuEvent>
#include <QPainter>

#include "ElaTheme.h"
#include "private/ElaTextPrivate.h"
ElaText::ElaText(QWidget* parent)
    : QLabel(parent), d_ptr(new ElaTextPrivate())
{
    Q_D(ElaText);
    d->q_ptr = this;
    d->_pTextStyle = ElaTextType::NoStyle;
    d->_pTextColor = QColor();
    d->_pElaIcon = ElaIconType::None;
    d->_pIconColor = QColor();
    setObjectName("ElaText");
    setStyleSheet("#ElaText{background-color:transparent;}");
    QFont textFont = font();
    textFont.setLetterSpacing(QFont::AbsoluteSpacing, d->_textSpacing);
    textFont.setPixelSize(28);
    setFont(textFont);
    setWordWrap(true);
    d->_themeMode = eTheme->getThemeMode();
    d->onThemeChanged(eTheme->getThemeMode());
    connect(eTheme, &ElaTheme::themeModeChanged, d, &ElaTextPrivate::onThemeChanged);
}

ElaText::ElaText(QString text, QWidget* parent)
    : ElaText(parent)
{
    setText(text);
}

ElaText::ElaText(QString text, int pixelSize, QWidget* parent)
    : ElaText(text, parent)
{
    QFont font = this->font();
    font.setPixelSize(pixelSize);
    setFont(font);
}

ElaText::~ElaText()
{
}

void ElaText::setIsWrapAnywhere(bool isWrapAnywhere)
{
    Q_D(ElaText);
    setWordWrap(isWrapAnywhere);
    d->_isWrapAnywhere = isWrapAnywhere;
}

bool ElaText::getIsWrapAnywhere() const
{
    Q_D(const ElaText);
    return d->_isWrapAnywhere;
}

void ElaText::setTextPixelSize(int size)
{
    QFont font = this->font();
    font.setPixelSize(size);
    setFont(font);
}

int ElaText::getTextPixelSize() const
{
    return this->font().pixelSize();
}

void ElaText::setTextPointSize(int size)
{
    QFont font = this->font();
    font.setPointSize(size);
    setFont(font);
}

int ElaText::getTextPointSize() const
{
    return this->font().pointSize();
}

void ElaText::setTextStyle(ElaTextType::TextStyle textStyle)
{
    Q_D(ElaText);
    QFont textFont = font();
    d->_pTextStyle = textStyle;
    switch (textStyle)
    {
    case ElaTextType::NoStyle:
    {
        break;
    }
    case ElaTextType::Caption:
    {
        textFont.setPixelSize(12);
        break;
    }
    case ElaTextType::Body:
    {
        textFont.setPixelSize(13);
        break;
    }
    case ElaTextType::BodyStrong:
    {
        textFont.setPixelSize(13);
        textFont.setWeight(QFont::DemiBold);
        break;
    }
    case ElaTextType::Subtitle:
    {
        textFont.setPixelSize(20);
        textFont.setWeight(QFont::DemiBold);
        break;
    }
    case ElaTextType::Title:
    {
        textFont.setPixelSize(28);
        textFont.setWeight(QFont::DemiBold);
        break;
    }
    case ElaTextType::TitleLarge:
    {
        textFont.setPixelSize(40);
        textFont.setWeight(QFont::DemiBold);
        break;
    }
    case ElaTextType::Display:
    {
        textFont.setPixelSize(48);
        textFont.setWeight(QFont::DemiBold);
        break;
    }
    }
    setFont(textFont);
}

ElaTextType::TextStyle ElaText::getTextStyle() const
{
    Q_D(const ElaText);
    return d->_pTextStyle;
}

void ElaText::setTextColor(QColor TextColor)
{
    Q_D(ElaText);
    d->_pTextColor = TextColor;
    Q_EMIT pTextColorChanged();
    const QColor textColor = TextColor.isValid() ? TextColor : ElaThemeColor(d->_themeMode, BasicText);
    QPalette palette = this->palette();
    palette.setColor(QPalette::Text, textColor);
    palette.setColor(QPalette::WindowText, textColor);
    setPalette(palette);
    update();
}

QColor ElaText::getTextColor() const
{
    return d_ptr->_pTextColor;
}

void ElaText::setElaIcon(ElaIconType::IconName elaIcon)
{
    Q_D(ElaText);
    d->_pElaIcon = elaIcon;
    updateGeometry();
    update();
    Q_EMIT pElaIconChanged();
}

ElaIconType::IconName ElaText::getElaIcon() const
{
    Q_D(const ElaText);
    return d->_pElaIcon;
}

void ElaText::setIconColor(QColor IconColor)
{
    Q_D(ElaText);
    d->_pIconColor = IconColor;
    Q_EMIT pIconColorChanged();
    update();
}

QColor ElaText::getIconColor() const
{
    return d_ptr->_pIconColor;
}

QSize ElaText::getNaturalTextSize() const
{
    Q_D(const ElaText);
    if (d->_pElaIcon != ElaIconType::None)
    {
        return d->_iconSize();
    }
    return d->_textSize(-1) + d->_contentsExtra();
}

QSize ElaText::sizeHint() const
{
    Q_D(const ElaText);
    if (d->_pElaIcon != ElaIconType::None)
    {
        return d->_iconSize().expandedTo(minimumSize());
    }
    //QLabel 已按 WordWrap 正确排版纯文本/富文本 只有任意断行时测量与绘制才交给自己
    if (!d->_isOwnLayout())
    {
        return QLabel::sizeHint();
    }
    d->_ensureLayout();
    return (d->_sizeHintTextSize + d->_contentsExtra()).expandedTo(minimumSize());
}

QSize ElaText::minimumSizeHint() const
{
    Q_D(const ElaText);
    if (d->_pElaIcon != ElaIconType::None)
    {
        return d->_iconSize().expandedTo(minimumSize());
    }
    if (!d->_isOwnLayout())
    {
        return QLabel::minimumSizeHint();
    }
    d->_ensureLayout();
    //宽度取最宽的不可断块 高度取单行 避免布局把文本压成 0 宽
    const QSize extra = d->_contentsExtra();
    const int height = qMin(d->_singleLineHeight + extra.height(), sizeHint().height());
    return QSize(d->_minimumTextSize.width() + extra.width(), height).expandedTo(minimumSize());
}

int ElaText::heightForWidth(int width) const
{
    Q_D(const ElaText);
    if (d->_pElaIcon != ElaIconType::None || !wordWrap())
    {
        return sizeHint().height();
    }
    if (!d->_isOwnLayout())
    {
        return QLabel::heightForWidth(width);
    }
    const QSize extra = d->_contentsExtra();
    return d->_textSize(qMax(0, width - extra.width())).height() + extra.height();
}

void ElaText::paintEvent(QPaintEvent* event)
{
    Q_D(ElaText);
    if (!d->_pTextColor.isValid() && palette().color(QPalette::WindowText) != ElaThemeColor(d->_themeMode, BasicText))
    {
        d->onThemeChanged(d->_themeMode);
    }
    if (d->_pElaIcon != ElaIconType::None)
    {
        QPainter painter(this);
        painter.save();
        painter.setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing | QPainter::TextAntialiasing);
        QFont iconFont = QFont("ElaAwesome");
        iconFont.setPixelSize(this->font().pixelSize());
        painter.setFont(iconFont);
        painter.setPen(d->_pIconColor.isValid() ? d->_pIconColor : ElaThemeColor(d->_themeMode, BasicText));
        painter.drawText(rect(), Qt::AlignCenter, QChar((unsigned short)d->_pElaIcon));
        painter.restore();
        return;
    }
    if (d->_isOwnLayout())
    {
        //QLabel 只按 WordWrap 排版 这里用同一份文本文档绘制 保证与测量一致（含富文本）
        QPainter painter(this);
        d->_paintText(&painter);
        return;
    }
    QLabel::paintEvent(event);
}
