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

#include "ScrollingCaptureSession.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QImage>

#include "src/gui/scrolling/ScrollingCaptureToolbar.h"

namespace {
constexpr int kCaptureIntervalMs = 250;
}

ScrollingCaptureSession::ScrollingCaptureSession(const QRect &captureRect, std::function<QPixmap()> captureFrame,
												 const QPixmap &initialFrame, const QSharedPointer<IConfig> &config,
												 QObject *parent) :
	QObject(parent),
	mCaptureRect(captureRect),
	mCaptureFrame(std::move(captureFrame)),
	mInitialFrame(initialFrame),
	mConfig(config),
	mTimer(new QTimer(this)),
	mToolbar(nullptr),
	mActive(false),
	mPaused(false),
	mHasCapturedFrame(false)
{
	mTimer->setInterval(kCaptureIntervalMs);
	connect(mTimer, &QTimer::timeout, this, &ScrollingCaptureSession::captureTick);
}

ScrollingCaptureSession::~ScrollingCaptureSession()
{
	if (mToolbar != nullptr) {
		mToolbar->hide();
		delete mToolbar;
		mToolbar = nullptr;
	}
}

void ScrollingCaptureSession::start()
{
	if (mActive) {
		return;
	}
	mActive = true;

	mToolbar = new ScrollingCaptureToolbar(mConfig);
	connect(mToolbar, &ScrollingCaptureToolbar::finished, this, &ScrollingCaptureSession::finish);
	connect(mToolbar, &ScrollingCaptureToolbar::canceled, this, &ScrollingCaptureSession::cancel);
	connect(mToolbar, &ScrollingCaptureToolbar::pauseToggled, this, &ScrollingCaptureSession::setPaused);
	mToolbar->showNear(mCaptureRect);

	if (!mInitialFrame.isNull()) {
		mStitcher.start(mInitialFrame.toImage());
		mHasCapturedFrame = true;
		updateStatus();
		mTimer->start();
	} else {
		// No frozen background available (transparent snipping area): wait for
		// the first timer tick so the first frame is taken after the snipping
		// area has closed and the screen has been repainted. Grabbing right
		// away can include the snipping area cursor in the first frame.
		mTimer->start();
	}
}

QImage ScrollingCaptureSession::grabFrame()
{
	const auto toolbarVisible = mToolbar != nullptr && mToolbar->isVisible();
	const auto toolbarOverlaps = toolbarVisible && mToolbar->geometry().intersects(mCaptureRect);
	if (toolbarOverlaps) {
		mToolbar->hide();
		QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
	}

	auto pixmap = mCaptureFrame();

	if (toolbarOverlaps && mToolbar != nullptr) {
		mToolbar->show();
		mToolbar->raise();
	}

	return pixmap.toImage();
}

void ScrollingCaptureSession::captureTick()
{
	if (!mActive || mPaused) {
		return;
	}

	auto frame = grabFrame();
	if (frame.isNull()) {
		return;
	}

	if (!mHasCapturedFrame) {
		mStitcher.start(frame);
		mHasCapturedFrame = true;
		updateStatus();
		return;
	}

	if (mStitcher.append(frame)) {
		updateStatus();
	} else if (mStitcher.reachedLimit() && mToolbar != nullptr) {
		mTimer->stop();
		mToolbar->setStatus(tr("Maximum capture size reached — click Done to finish"));
	}
}

void ScrollingCaptureSession::updateStatus()
{
	if (mToolbar == nullptr) {
		return;
	}
	const auto size = mStitcher.resultSize();
	mToolbar->setStatus(tr("Captured %1 × %2 px — scroll, then click Done").arg(size.width()).arg(size.height()));
}

void ScrollingCaptureSession::finish()
{
	if (!mActive) {
		return;
	}
	mActive = false;
	mTimer->stop();
	if (mToolbar != nullptr) {
		mToolbar->hide();
	}

	auto result = mStitcher.result();
	if (!result.isNull()) {
		emit finished(QPixmap::fromImage(result));
	} else {
		emit canceled();
	}
	deleteLater();
}

void ScrollingCaptureSession::cancel()
{
	if (!mActive && mToolbar == nullptr) {
		return;
	}
	mActive = false;
	mTimer->stop();
	if (mToolbar != nullptr) {
		mToolbar->hide();
	}
	emit canceled();
	deleteLater();
}

void ScrollingCaptureSession::setPaused(bool paused)
{
	mPaused = paused;
	if (mToolbar == nullptr) {
		return;
	}
	if (paused) {
		mTimer->stop();
	} else {
		mTimer->start();
		updateStatus();
	}
}
