/*
 * Copyright (C) 2026 Damir Porobic <damir.porobic@gmx.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 */

#include "ScrollingCaptureToolbar.h"

#include <QHBoxLayout>
#include <QGuiApplication>
#include <QPainter>
#include <QScreen>

#ifdef Q_OS_MACOS
#include "src/backend/imageGrabber/MacWrapper.h"
#endif

namespace {
constexpr qreal kBorderWidth = 2.0;
}

ScrollingCaptureToolbar::ScrollingCaptureToolbar(const QSharedPointer<IConfig> &config, QWidget *parent) :
	QWidget(parent),
	mStatusLabel(new QLabel(this)),
	mPauseButton(new QPushButton(this)),
	mDoneButton(new QPushButton(this)),
	mCancelButton(new QPushButton(this)),
	mPaused(false),
	mBorderEnabled(config->scrollingCaptureToolbarBorderEnabled()),
	mBorderColor(config->scrollingCaptureToolbarBorderColor())
{
	initGui();
}

void ScrollingCaptureToolbar::initGui()
{
	setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus);
	setAttribute(Qt::WA_ShowWithoutActivating);

	mStatusLabel->setText(tr("Scroll the selected area, then click Done"));
	mPauseButton->setText(tr("Pause"));
	mDoneButton->setText(tr("Done"));
	mCancelButton->setText(tr("Cancel"));

	auto layout = new QHBoxLayout(this);
	layout->setContentsMargins(10, 6, 10, 6);
	layout->setSpacing(8);
	layout->addWidget(mStatusLabel);
	layout->addWidget(mPauseButton);
	layout->addWidget(mDoneButton);
	layout->addWidget(mCancelButton);

	connect(mPauseButton, &QPushButton::clicked, this, [this]() {
		setPaused(!mPaused);
		emit pauseToggled(mPaused);
	});
	connect(mDoneButton, &QPushButton::clicked, this, &ScrollingCaptureToolbar::finished);
	connect(mCancelButton, &QPushButton::clicked, this, &ScrollingCaptureToolbar::canceled);
}

void ScrollingCaptureToolbar::showNear(const QRect &captureRect)
{
	adjustSize();

	auto screen = QGuiApplication::screenAt(captureRect.center());
	if (screen == nullptr) {
		screen = QGuiApplication::primaryScreen();
	}
	if (screen == nullptr) {
		show();
		return;
	}

	const auto available = screen->availableGeometry();
	auto x = qBound(available.left(), captureRect.left(), qMax(available.left(), available.right() - width() + 1));
	auto y = captureRect.bottom() + 12;
	if (y + height() > available.bottom()) {
		y = captureRect.top() - height() - 12;
	}
	if (y < available.top()) {
		y = available.top();
	}
	move(x, y);
	show();
	raise();
#ifdef Q_OS_MACOS
	MacWrapper::preventWindowHidingOnDeactivate(this);
#endif
}

void ScrollingCaptureToolbar::setStatus(const QString &status)
{
	mStatusLabel->setText(status);
	adjustSize();
}

void ScrollingCaptureToolbar::setPaused(bool paused)
{
	mPaused = paused;
	mPauseButton->setText(paused ? tr("Resume") : tr("Pause"));
	mStatusLabel->setText(paused ? tr("Paused — click Resume to continue") : tr("Scroll the selected area, then click Done"));
}

void ScrollingCaptureToolbar::paintEvent(QPaintEvent *event)
{
	QWidget::paintEvent(event);

	if (!mBorderEnabled) {
		return;
	}

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, false);
	painter.setPen(QPen(mBorderColor, kBorderWidth));
	painter.setBrush(Qt::NoBrush);
	painter.drawRect(QRectF(rect()).adjusted(kBorderWidth / 2.0, kBorderWidth / 2.0, -kBorderWidth / 2.0, -kBorderWidth / 2.0));
}
