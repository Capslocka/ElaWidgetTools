#include "ElaFlyoutPrivate.h"

#include <QApplication>
#include <QCursor>
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QScreen>

#include "ElaFlyout.h"

ElaFlyoutPrivate::ElaFlyoutPrivate(QObject* parent)
    : QObject(parent)
{
}

ElaFlyoutPrivate::~ElaFlyoutPrivate()
{
}

void ElaFlyoutPrivate::_setTarget(QWidget* target)
{
    if (_target == target)
    {
        return;
    }
    if (!_target.isNull())
    {
        _target->removeEventFilter(this);
    }
    if (!_targetWindow.isNull())
    {
        _targetWindow->removeEventFilter(this);
    }
    _target = target;
    _targetWindow = target ? target->window() : nullptr;
    if (!_target.isNull())
    {
        _target->installEventFilter(this);
    }
    //锚点本身就是窗口时不重复安装
    if (!_targetWindow.isNull() && _targetWindow != _target.data())
    {
        _targetWindow->installEventFilter(this);
    }
}

void ElaFlyoutPrivate::_updateSize()
{
    Q_Q(ElaFlyout);
    if (!_contentWidget)
    {
        q->setFixedWidth(280);
        int contentHeight = _shadowBorderWidth * 2 + 12;
        int textWidth = 280 - _shadowBorderWidth * 2 - 30;
        if (!_pTitle.isEmpty())
        {
            QFont titleFont = q->font();
            titleFont.setPixelSize(14);
            titleFont.setBold(true);
            QFontMetrics tfm(titleFont);
            contentHeight += tfm.height() + 6;
        }
        if (!_pContent.isEmpty())
        {
            QFont contentFont = q->font();
            contentFont.setPixelSize(13);
            QFontMetrics cfm(contentFont);
            QRect br = cfm.boundingRect(QRect(0, 0, textWidth, 0), Qt::TextWordWrap, _pContent);
            contentHeight += br.height() + 8;
        }
        contentHeight += 12;
        q->setFixedHeight(contentHeight);
    }
    else
    {
        q->setMinimumWidth(0);
        q->setMaximumWidth(QWIDGETSIZE_MAX);
        q->setMinimumHeight(0);
        q->setMaximumHeight(QWIDGETSIZE_MAX);
        q->adjustSize();
    }
}

void ElaFlyoutPrivate::_calculatePosition()
{
    Q_Q(ElaFlyout);
    if (_target.isNull())
    {
        return;
    }
    const QPoint targetTopLeft = _target->mapToGlobal(QPoint(0, 0));
    int x = targetTopLeft.x() + (_target->width() - q->width()) / 2;
    int y = targetTopLeft.y() + _target->height() + 5;

    QScreen* screen = QApplication::screenAt(targetTopLeft);
    if (screen)
    {
        QRect screenRect = screen->availableGeometry();
        if (x < screenRect.left())
        {
            x = screenRect.left();
        }
        if (x + q->width() > screenRect.right())
        {
            x = screenRect.right() - q->width();
        }
        if (y + q->height() > screenRect.bottom())
        {
            y = targetTopLeft.y() - q->height() - 5;
        }
        if (y < screenRect.top())
        {
            y = screenRect.top();
        }
    }
    q->move(x, y);
}

bool ElaFlyoutPrivate::_isAnchorOrSelf(const QPoint& globalPos) const
{
    Q_Q(const ElaFlyout);
    if (!_target.isNull())
    {
        const QRect targetRect(_target->mapToGlobal(QPoint(0, 0)), _target->size());
        if (targetRect.contains(globalPos))
        {
            return true;
        }
    }
    return QRect(q->mapToGlobal(QPoint(0, 0)), q->size()).contains(globalPos);
}

bool ElaFlyoutPrivate::eventFilter(QObject* watched, QEvent* event)
{
    Q_Q(ElaFlyout);
    const bool isTarget = !_target.isNull() && watched == _target.data();
    const bool isTargetWindow = !_targetWindow.isNull() && watched == _targetWindow.data();

    //锚点或窗口移动时跟随
    if (isTarget || isTargetWindow)
    {
        switch (event->type())
        {
        case QEvent::Move:
        case QEvent::Resize:
            if (q->isVisible())
            {
                _calculatePosition();
            }
            break;
        case QEvent::Hide:
        case QEvent::Destroy:
            if (q->isVisible())
            {
                q->closeFlyout();
            }
            break;
        default:
            break;
        }
    }

    if (_pIsHoverShow)
    {
        //hover 模式不接管锚点点击
        if (isTarget)
        {
            switch (event->type())
            {
            case QEvent::Enter:
                if (!q->isVisible())
                {
                    q->showFlyout(_target.data());
                }
                break;
            case QEvent::MouseMove:
            {
                //拖动时收不到 Leave 用事件自带的位置判断
                QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                const QPoint globalPos = mouseEvent->globalPosition().toPoint();
#else
                const QPoint globalPos = mouseEvent->globalPos();
#endif
                if (q->isVisible() && !_isAnchorOrSelf(globalPos))
                {
                    q->closeFlyout();
                }
                break;
            }
            case QEvent::Leave:
                //进入子控件也会收到 Leave 仍在锚点或浮层内就不关
                if (q->isVisible() && !_isAnchorOrSelf(QCursor::pos()))
                {
                    q->closeFlyout();
                }
                break;
            default:
                break;
            }
        }
        return QObject::eventFilter(watched, event);
    }

    if (_pIsLightDismiss && q->isVisible() && event->type() == QEvent::MouseButtonPress)
    {
        QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        const QPoint globalPos = mouseEvent->globalPosition().toPoint();
#else
        const QPoint globalPos = mouseEvent->globalPos();
#endif
        if (!_isAnchorOrSelf(globalPos))
        {
            q->closeFlyout();
            return false;
        }
    }
    return QObject::eventFilter(watched, event);
}

void ElaFlyoutPrivate::_doShowAnimation()
{
    Q_Q(ElaFlyout);
    //先透明再显示 避免首帧露出窗口底色
    q->setWindowOpacity(0.0);
    q->show();
    q->raise();

    if (_showAnimation == nullptr)
    {
        _showAnimation = new QPropertyAnimation(q, "windowOpacity", q);
        _showAnimation->setDuration(250);
        _showAnimation->setStartValue(0.0);
        _showAnimation->setEndValue(1.0);
        _showAnimation->setEasingCurve(QEasingCurve::InOutCubic);
    }
    _showAnimation->stop();
    _showAnimation->start();
}
