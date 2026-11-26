#ifndef ELATEXT_H
#define ELATEXT_H

#include <QColor>
#include <QLabel>

#include "ElaDef.h"
#include "ElaProperty.h"
class ElaTextPrivate;
class ELA_EXPORT ElaText : public QLabel
{
    Q_OBJECT
    Q_Q_CREATE(ElaText)
    Q_PROPERTY_CREATE_Q_H(bool, IsWrapAnywhere)
    Q_PROPERTY_CREATE_Q_H(int, TextPixelSize)
    Q_PROPERTY_CREATE_Q_H(int, TextPointSize)
    Q_PROPERTY_CREATE_Q_H(ElaTextType::TextStyle, TextStyle)
    Q_PROPERTY_CREATE_Q_H(QColor, TextColor)
    Q_PROPERTY_CREATE_Q_H(ElaIconType::IconName, ElaIcon)
    Q_PROPERTY_CREATE_Q_H(QColor, IconColor)
public:
    explicit ElaText(QWidget* parent = nullptr);
    explicit ElaText(QString text, QWidget* parent = nullptr);
    explicit ElaText(QString text, int pixelSize, QWidget* parent = nullptr);
    ~ElaText() override;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    int heightForWidth(int width) const override;
    //不折行时的自然文本尺寸 供需要按内容自适应宽度的部件（如 ToolTip）使用
    QSize getNaturalTextSize() const;

protected:
    virtual void paintEvent(QPaintEvent* event) override;
};

#endif // ELATEXT_H
