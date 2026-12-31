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

#ifndef KSNIP_SCROLLINGCAPTURESESSION_H
#define KSNIP_SCROLLINGCAPTURESESSION_H

#include <QObject>
#include <QRect>
#include <QPixmap>
#include <QSharedPointer>
#include <QTimer>
#include <functional>

#include "ScrollingImageStitcher.h"
#include "src/backend/config/IConfig.h"

class ScrollingCaptureToolbar;

class ScrollingCaptureSession : public QObject
{
	Q_OBJECT
public:
	explicit ScrollingCaptureSession(const QRect &captureRect, std::function<QPixmap()> captureFrame,
									 const QPixmap &initialFrame, const QSharedPointer<IConfig> &config,
									 QObject *parent = nullptr);
	~ScrollingCaptureSession() override;

	void start();

signals:
	void finished(const QPixmap &result) const;
	void canceled() const;

private:
	QRect mCaptureRect;
	std::function<QPixmap()> mCaptureFrame;
	QPixmap mInitialFrame;
	QSharedPointer<IConfig> mConfig;
	QTimer *mTimer;
	ScrollingCaptureToolbar *mToolbar;
	ScrollingImageStitcher mStitcher;
	bool mActive;
	bool mPaused;
	bool mHasCapturedFrame;

	QImage grabFrame();
	void captureTick();
	void updateStatus();
	void finish();
	void cancel();
	void setPaused(bool paused);
};

#endif //KSNIP_SCROLLINGCAPTURESESSION_H
