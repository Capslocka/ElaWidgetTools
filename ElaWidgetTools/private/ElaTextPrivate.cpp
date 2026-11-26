#include "ElaTextPrivate.h"

#include <QAbstractTextDocumentLayout>
#include <QFontMetrics>
#include <QPainter>
#include <QTextDocument>
#include <QtMath>

#include "ElaText.h"
#include "ElaTheme.h"

ElaTextPrivate::ElaTextPrivate(QObject* parent)
    : QObject{parent}
{
}

ElaTextPrivate::~ElaTextPrivate()
{
    delete _textDoc;
    _textDoc = nullptr;
}

void ElaTextPrivate::onThemeChanged(ElaThemeType::ThemeMode themeMode)
{
    Q_Q(ElaText);
    _themeMode = themeMode;
    const QColor textColor = _pTextColor.isValid() ? _pTextColor : ElaThemeColor(_themeMode, BasicText);
    QPalette palette = q->palette();
    palette.setColor(QPalette::Text, textColor);
    palette.setColor(QPalette::WindowText, textColor);
    q->setPalette(palette);
}

bool ElaTextPrivate::_isRichText() const
{
    const ElaText* q = q_func();
    switch (q->textFormat())
    {
    case Qt::PlainText:
        return false;
    case Qt::RichText:
        return true;
    default:
        break;
    }
    return Qt::mightBeRichText(q->text());
}

QTextOption::WrapMode ElaTextPrivate::_wrapMode() const
{
    const ElaText* q = q_func();
    if (!q->wordWrap())
    {
        return QTextOption::ManualWrap;
    }
    return _isWrapAnywhere ? QTextOption::WrapAnywhere : QTextOption::WordWrap;
}

QTextDocument* ElaTextPrivate::_textDocument() const
{
    const ElaText* q = q_func();
    const QString currentText = q->text();
    const QFont currentFont = q->font();
    const Qt::TextFormat currentFormat = q->textFormat();
    if (_textDoc == nullptr)
    {
        _textDoc = new QTextDocument();
        _textDoc->setDocumentMargin(0);
        _textDoc->setUndoRedoEnabled(false);
        _layoutDirty = true;
    }
    if (_cachedText != currentText || _cachedFont != currentFont || _cachedFormat != currentFormat)
    {
        _cachedText = currentText;
        _cachedFont = currentFont;
        _cachedFormat = currentFormat;
        _textDoc->setDefaultFont(currentFont);
        if (_isRichText())
        {
            _textDoc->setHtml(currentText);
        }
        else
        {
            _textDoc->setPlainText(currentText);
        }
        _layoutDirty = true;
    }
    //换行策略和对齐可能被外部修改 测量与绘制必须使用同一套排版参数
    QTextOption option = _textDoc->defaultTextOption();
    const QTextOption::WrapMode wrapMode = _wrapMode();
    const Qt::Alignment alignment = q->alignment();
    if (option.wrapMode() != wrapMode || option.alignment() != alignment)
    {
        option.setWrapMode(wrapMode);
        option.setAlignment(alignment);
        _textDoc->setDefaultTextOption(option);
        _layoutDirty = true;
    }
    return _textDoc;
}

bool ElaTextPrivate::_isOwnLayout() const
{
    const ElaText* q = q_func();
    return q->wordWrap() && _isWrapAnywhere;
}

void ElaTextPrivate::_ensureLayout() const
{
    QTextDocument* doc = _textDocument();
    if (!_layoutDirty)
    {
        return;
    }
    _layoutDirty = false;
    //最小宽度：WrapAnywhere 下最宽的不可断块退化为单个字符
    doc->setTextWidth(0);
    QSizeF size = doc->documentLayout()->documentSize();
    _minimumTextSize = QSize(qCeil(size.width()), qCeil(size.height()));
    //单行高度
    doc->setTextWidth(QWIDGETSIZE_MAX);
    size = doc->documentLayout()->documentSize();
    _singleLineHeight = qCeil(size.height());
    //提示尺寸沿用 Qt 的“黄金比例”宽度策略 长文本不会在布局中撑出超宽
    doc->adjustSize();
    size = doc->documentLayout()->documentSize();
    _sizeHintTextSize = QSize(qCeil(size.width()), qCeil(size.height()));
}

QSize ElaTextPrivate::_contentsExtra() const
{
    const ElaText* q = q_func();
    const QMargins margins = q->contentsMargins();
    const int frameExtra = 2 * (q->margin() + q->frameWidth());
    return QSize(margins.left() + margins.right() + frameExtra,
                 margins.top() + margins.bottom() + frameExtra);
}

QSize ElaTextPrivate::_textSize(int width) const
{
    QTextDocument* doc = _textDocument();
    doc->setTextWidth(width < 0 ? -1 : width);
    const QSizeF size = doc->documentLayout()->documentSize();
    return QSize(qCeil(size.width()), qCeil(size.height()));
}

QSize ElaTextPrivate::_iconSize() const
{
    const ElaText* q = q_func();
    QFont iconFont = q->font();
    iconFont.setFamily("ElaAwesome");
    const QFontMetrics iconMetrics(iconFont);
    const QChar iconChar((unsigned short)_pElaIcon);
    return QSize(qMax(iconMetrics.horizontalAdvance(iconChar), iconMetrics.height()), iconMetrics.height());
}

void ElaTextPrivate::_paintText(QPainter* painter) const
{
    const ElaText* q = q_func();
    QTextDocument* doc = _textDocument();
    QRect contentRect = q->contentsRect();
    contentRect.adjust(q->margin(), q->margin(), -q->margin(), -q->margin());
    doc->setTextWidth(qMax(0, contentRect.width()));

    const qreal docHeight = doc->documentLayout()->documentSize().height();
    const Qt::Alignment alignment = q->alignment();
    qreal offsetY = 0;
    if (alignment & Qt::AlignVCenter)
    {
        offsetY = qMax((contentRect.height() - docHeight) / 2.0, 0.0);
    }
    else if (alignment & Qt::AlignBottom)
    {
        offsetY = qMax(contentRect.height() - docHeight, 0.0);
    }

    QPalette palette = q->palette();
    if (!q->isEnabled())
    {
        palette.setCurrentColorGroup(QPalette::Disabled);
    }
    const QColor textColor = _pTextColor.isValid() ? _pTextColor : palette.color(QPalette::WindowText);
    QAbstractTextDocumentLayout::PaintContext context;
    context.palette = palette;
    context.palette.setColor(QPalette::Text, textColor);
    context.palette.setColor(QPalette::WindowText, textColor);

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    painter->translate(contentRect.x(), contentRect.y() + offsetY);
    painter->setClipRect(QRectF(0, 0, contentRect.width(), contentRect.height()));
    doc->documentLayout()->draw(painter, context);
    painter->restore();
}
