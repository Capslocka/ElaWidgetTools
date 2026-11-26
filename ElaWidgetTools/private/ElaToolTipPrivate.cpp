#include "ElaToolTipPrivate.h"

#include <QEvent>
#include <QMargins>
#include <QPropertyAnimation>
#include <QTimer>
#include <QVBoxLayout>

#include "ElaText.h"
#include "ElaToolTip.h"
ElaToolTipPrivate::ElaToolTipPrivate(QObject* parent)
    : QObject{parent}
{
    _pOpacity = 1;
}

ElaToolTipPrivate::~ElaToolTipPrivate()
{
}

bool ElaToolTipPrivate::eventFilter(QObject* watched, QEvent* event)
{
    Q_Q(ElaToolTip);
    switch (event->type())
    {
    case QEvent::Enter:
    {
        QTimer::singleShot(_pShowDelayMsec, this, [=]() {
            _doShowAnimation();
        });
        if (_pDisplayMsec > -1)
        {
            QTimer::singleShot(_pDisplayMsec, this, [=]() {
                q->hide();
            });
        }
        break;
    }
    case QEvent::Leave:
    {
        QTimer::singleShot(_pHideDelayMsec, this, [=]() {
            q->hide();
        });
        break;
    }
    case QEvent::HoverMove:
    case QEvent::MouseMove:
    {
        _updatePos();
        break;
    }
    case QEvent::ToolTip:
        return true; // 防止系统默认的tooltip弹出
    default:
    {
        break;
    }
    }
    return QObject::eventFilter(watched, event);
}

void ElaToolTipPrivate::_doShowAnimation()
{
    Q_Q(ElaToolTip);
    QPoint cursorPoint = QCursor::pos();
    q->move(cursorPoint.x() + 10, cursorPoint.y());
    q->show();
    QPropertyAnimation* showAnimation = new QPropertyAnimation(q, "windowOpacity");
    showAnimation->setEasingCurve(QEasingCurve::InOutSine);
    showAnimation->setDuration(250);
    showAnimation->setStartValue(0);
    showAnimation->setEndValue(1);
    showAnimation->start(QAbstractAnimation::DeleteWhenStopped);
}

void ElaToolTipPrivate::_updatePos()
{
    Q_Q(ElaToolTip);
    if (q->isVisible())
    {
        QPoint cursorPoint = QCursor::pos();
        q->move(cursorPoint.x() + 10, cursorPoint.y());
    }
}

void ElaToolTipPrivate::_adjustSize()
{
    Q_Q(ElaToolTip);
    if (_toolTipText == nullptr || _mainLayout == nullptr)
    {
        return;
    }
    if (_pCustomWidget != nullptr)
    {
        _pCustomWidget->adjustSize();
        q->adjustSize();
        return;
    }
    const QMargins margins = _mainLayout->contentsMargins();
    const int maxContentWidth = qMax(60, 500 - margins.left() - margins.right());

    //单行放得下就交给布局按自然宽度铺开 否则压到上限宽度再由 heightForWidth 计算折行高度
    const bool needWrap = _toolTipText->getNaturalTextSize().width() > maxContentWidth;
    if (needWrap)
    {
        _toolTipText->setIsWrapAnywhere(true);
        _toolTipText->setFixedWidth(maxContentWidth);
    }
    else
    {
        _toolTipText->setIsWrapAnywhere(false);
        _toolTipText->setMinimumWidth(0);
        _toolTipText->setMaximumWidth(QWIDGETSIZE_MAX);
    }
    q->adjustSize();
}
