#ifndef ELATEXTPRIVATE_H
#define ELATEXTPRIVATE_H

#include <QColor>
#include <QFont>
#include <QObject>
#include <QSize>
#include <QString>
#include <QTextOption>

#include "ElaDef.h"
class QTextDocument;
class QPainter;
class ElaText;
class ElaTextPrivate : public QObject
{
    Q_OBJECT
    Q_D_CREATE(ElaText)
    Q_PROPERTY_CREATE_D(ElaTextType::TextStyle, TextStyle)
    Q_PROPERTY_CREATE_D(QColor, TextColor)
    Q_PROPERTY_CREATE_D(ElaIconType::IconName, ElaIcon)
    Q_PROPERTY_CREATE_D(QColor, IconColor)
public:
    explicit ElaTextPrivate(QObject* parent = nullptr);
    ~ElaTextPrivate() override;
    Q_SLOT void onThemeChanged(ElaThemeType::ThemeMode themeMode);

private:
    bool _isRichText() const;
    QTextOption::WrapMode _wrapMode() const;
    QTextDocument* _textDocument() const;
    //QLabel 自身按 WordWrap 排版 只有开启任意断行时才需要自绘/自测
    bool _isOwnLayout() const;
    //同步排版参数 并刷新缓存的三种测量结果
    void _ensureLayout() const;
    QSize _contentsExtra() const;
    //width < 0 表示不折行 传入的是文本可用宽度（不含 margin/frame）
    QSize _textSize(int width) const;
    QSize _iconSize() const;
    void _paintText(QPainter* painter) const;

    ElaThemeType::ThemeMode _themeMode;
    bool _isWrapAnywhere{false};
    qreal _textSpacing{0.5};

    mutable QTextDocument* _textDoc{nullptr};
    mutable QString _cachedText;
    mutable QFont _cachedFont;
    mutable Qt::TextFormat _cachedFormat{Qt::AutoText};
    mutable bool _layoutDirty{true};
    mutable QSize _sizeHintTextSize;
    mutable QSize _minimumTextSize;
    mutable int _singleLineHeight{0};
};

#endif // ELATEXTPRIVATE_H
