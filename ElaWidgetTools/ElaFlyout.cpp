#include "ElaFlyout.h"

#include <QApplication>
#include <QPainter>
#include <QPropertyAnimation>
#include <QVBoxLayout>

#include "ElaFlyoutPrivate.h"
#include "ElaTheme.h"
Q_PROPERTY_CREATE_Q_CPP(ElaFlyout, int, BorderRadius)
Q_PROPERTY_CREATE_Q_CPP(ElaFlyout, QString, Title)
Q_PROPERTY_CREATE_Q_CPP(ElaFlyout, QString, Content)
Q_PROPERTY_CREATE_Q_CPP(ElaFlyout, bool, IsLightDismiss)
Q_PROPERTY_CREATE_Q_CPP(ElaFlyout, bool, IsHoverShow)

ElaFlyout::ElaFlyout(QWidget *parent)
	: QWidget(parent), d_ptr(new ElaFlyoutPrivate())
{
	Q_D(ElaFlyout);
	d->q_ptr = this;
	d->_pBorderRadius = 8;
	d->_pIsLightDismiss = true;
	d->_pIsHoverShow = false;
	setObjectName("ElaFlyout");
	setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
	setAttribute(Qt::WA_TranslucentBackground);
	d->_mainLayout = new QVBoxLayout(this);
	int margin = d->_shadowBorderWidth + 8;
	d->_mainLayout->setContentsMargins(margin, margin, margin, margin);

	d->_themeMode = eTheme->getThemeMode();
	connect(eTheme, &ElaTheme::themeModeChanged, this, [=](ElaThemeType::ThemeMode themeMode)
	{
		d->_themeMode = themeMode;
		update();
	});
	hide();
}

ElaFlyout::~ElaFlyout()
{
}

void ElaFlyout::setContentWidget(QWidget *widget)
{
	Q_D(ElaFlyout);
	if (!widget || widget == this)
	{
		return;
	}
	if (d->_contentWidget)
	{
		d->_mainLayout->removeWidget(d->_contentWidget);
		d->_contentWidget->deleteLater();
	}
	d->_contentWidget = widget;
	d->_mainLayout->addWidget(widget);
}

void ElaFlyout::setTarget(QWidget *target)
{
	Q_D(ElaFlyout);
	d->_setTarget(target);
}

QWidget *ElaFlyout::getTarget() const
{
	return d_ptr->_target.data();
}

void ElaFlyout::showFlyout(QWidget *target)
{
	Q_D(ElaFlyout);
	if (!target)
	{
		return;
	}
	const bool isSameTarget = d->_target == target;
	d->_setTarget(target);
	d->_updateSize();
	d->_calculatePosition();
	setAttribute(Qt::WA_ShowWithoutActivating, d->_pIsHoverShow);

	//hover 模式只做幂等显示
	if (d->_pIsHoverShow)
	{
		if (!isVisible())
		{
			d->_doShowAnimation();
		}
		return;
	}
	if (isVisible() && isSameTarget)
	{
		closeFlyout();
		return;
	}
	d->_doShowAnimation();
	if (d->_pIsLightDismiss)
	{
		qApp->installEventFilter(d);
	}
}

void ElaFlyout::closeFlyout()
{
	Q_D(ElaFlyout);
	qApp->removeEventFilter(d);
	if (d->_showAnimation != nullptr)
	{
		d->_showAnimation->stop();
	}
	hide();
	Q_EMIT closed();
}

void ElaFlyout::paintEvent(QPaintEvent *event)
{
	Q_D(ElaFlyout);
	QPainter painter(this);
	painter.save();
	painter.setRenderHint(QPainter::Antialiasing);
	// Shadow
	eTheme->drawEffectShadow(&painter, rect(), d->_shadowBorderWidth, d->_pBorderRadius);
	QRect foregroundRect = rect();
	foregroundRect.adjust(d->_shadowBorderWidth, d->_shadowBorderWidth, -d->_shadowBorderWidth, -d->_shadowBorderWidth);
	painter.setPen(ElaThemeColor(d->_themeMode, PopupBorder));
	painter.setBrush(ElaThemeColor(d->_themeMode, PopupBase));
	painter.drawRoundedRect(foregroundRect, d->_pBorderRadius, d->_pBorderRadius);

	if (!d->_contentWidget)
	{
		int textX = foregroundRect.x() + 12;
		int textY = foregroundRect.y() + 12;
		int textWidth = foregroundRect.width() - 24;

		// Title
		if (!d->_pTitle.isEmpty())
		{
			QFont titleFont = painter.font();
			titleFont.setPixelSize(14);
			titleFont.setBold(true);
			painter.setFont(titleFont);
			painter.setPen(ElaThemeColor(d->_themeMode, BasicText));
			QRect titleRect(textX, textY, textWidth, painter.fontMetrics().height());
			painter.drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter, d->_pTitle);
			textY += titleRect.height() + 6;
		}

		// Content
		if (!d->_pContent.isEmpty())
		{
			QFont contentFont = painter.font();
			contentFont.setPixelSize(13);
			contentFont.setBold(false);
			painter.setFont(contentFont);
			painter.setPen(ElaThemeColor(d->_themeMode, BasicDetailsText));
			QRect contentRect(textX, textY, textWidth, foregroundRect.bottom() - textY - 12);
			painter.drawText(contentRect, Qt::AlignLeft | Qt::TextWordWrap, d->_pContent);
		}
	}
	painter.restore();
}
