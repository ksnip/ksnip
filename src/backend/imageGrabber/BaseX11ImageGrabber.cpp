/*
 *  Copyright (C) 2016 Damir Porobic <https://github.com/damirporobic>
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#include "BaseX11ImageGrabber.h"

BaseX11ImageGrabber::BaseX11ImageGrabber(X11Wrapper *x11Wrapper, const QSharedPointer<IConfig> &config) :
	AbstractRectAreaImageGrabber(new X11SnippingArea(config), config),
	mX11Wrapper(x11Wrapper)
{
	addSupportedCaptureMode(CaptureModes::RectArea);
	addSupportedCaptureMode(CaptureModes::LastRectArea);
	addSupportedCaptureMode(CaptureModes::FullScreen);
	addSupportedCaptureMode(CaptureModes::CurrentScreen);
	addSupportedCaptureMode(CaptureModes::ActiveWindow);
	addSupportedCaptureMode(CaptureModes::Scrolling);
}

BaseX11ImageGrabber::~BaseX11ImageGrabber()
{
    delete mX11Wrapper;
}

bool BaseX11ImageGrabber::isSnippingAreaBackgroundTransparent() const
{
	return mX11Wrapper->isCompositorActive() && AbstractRectAreaImageGrabber::isSnippingAreaBackgroundTransparent();
}

QRect BaseX11ImageGrabber::activeWindowRect() const
{
	auto rect = mX11Wrapper->getActiveWindowRect();
	return mHdpiScaler.unscale(rect);
}

void BaseX11ImageGrabber::activateWindowAt(const QPoint &position)
{
	const auto nativePosition = mHdpiScaler.scale(QRect(position, QSize(1, 1))).topLeft();
	mX11Wrapper->activateWindowAt(nativePosition);
}

QRect BaseX11ImageGrabber::fullScreenRect() const
{
	auto rect = mX11Wrapper->getFullScreenRect();
	return mHdpiScaler.unscale(rect);
}

CursorDto BaseX11ImageGrabber::getCursorWithPosition() const
{
	return mX11Wrapper->getCursorWithPosition();
}

QPixmap BaseX11ImageGrabber::getScreenshotFromBackground() const
{
	auto copyRect = mCaptureRect.translated(-fullScreenRect().topLeft());
	return snippingAreaBackground().copy(mHdpiScaler.scale(copyRect));
}
