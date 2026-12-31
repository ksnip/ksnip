/*
 * Copyright (C) 2017 Damir Porobic <damir.porobic@gmx.com>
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
 */

#include "AbstractRectAreaImageGrabber.h"
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
#include <QDesktopWidget>
#endif

#include <QPainter>
#include <QScreen>

#include "src/backend/scrolling/ScrollingCaptureSession.h"

AbstractRectAreaImageGrabber::AbstractRectAreaImageGrabber(AbstractSnippingArea *snippingArea, const QSharedPointer<IConfig> &config) :
	AbstractImageGrabber(config),
	mSnippingArea(snippingArea)
{
    Q_ASSERT(mSnippingArea != nullptr);

    connectSnippingAreaCancel();
}

AbstractRectAreaImageGrabber::~AbstractRectAreaImageGrabber()
{
    delete mSnippingArea;
}

void AbstractRectAreaImageGrabber::grabImage(CaptureModes captureMode, bool captureCursor, int delay)
{
    setIsCaptureCursorEnabled(captureCursor);
    setCaptureDelay(delay);
    setCaptureMode(captureMode);
	mFreezeImageWhileSnipping = mConfig->freezeImageWhileSnippingEnabled();

    if (isRectAreaCaptureWithoutBackground()) {
        openSnippingAreaWithoutBackground();
    } else {
        QTimer::singleShot(captureDelay(), this, &AbstractRectAreaImageGrabber::prepareGrab);
    }
}

/*
 * Returns the rect of the screen where the mouse cursor is currently located
 */
QRect AbstractRectAreaImageGrabber::currentScreenRect() const
{
    auto screen = QGuiApplication::screenAt(QCursor::pos());
    if (screen == nullptr) {
        screen = QGuiApplication::primaryScreen();
    }
    return screen->geometry();
}

QRect AbstractRectAreaImageGrabber::lastRectArea() const
{
	auto rectArea = mConfig->lastRectArea();
	if(rectArea.isNull()) {
		qWarning("ImageGrabber: No RectArea found, capturing full screen.");
		return fullScreenRect();
	}
	return rectArea;
}

void AbstractRectAreaImageGrabber::openSnippingAreaWithoutBackground()
{
	connectSnippingAreaFinish();
    mSnippingArea->showWithoutBackground();
}

void AbstractRectAreaImageGrabber::openSnippingAreaWithBackground(const QPixmap& background)
{
	connectSnippingAreaFinish();
    mSnippingArea->showWithBackground(background);
}

QRect AbstractRectAreaImageGrabber::selectedSnippingAreaRect() const
{
    return mSnippingArea->selectedRectArea();
}

QPixmap AbstractRectAreaImageGrabber::snippingAreaBackground() const
{
	return mSnippingArea->background();
}

QPixmap AbstractRectAreaImageGrabber::getScreenshotFromRect(const QRect &rect) const
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	// QScreen::grabWindow() interprets its coordinates relative to the screen
	// it is called on, not relative to the virtual desktop. Passing virtual
	// desktop coordinates to the primary screen therefore offsets the whole
	// grab by that screen's position, which on a multi-monitor setup shifts
	// the captured image sideways. Grab each screen at its own origin instead
	// and compose them at their virtual desktop positions.
	QPixmap composed(rect.size());
	composed.fill(Qt::transparent);

	QPainter painter(&composed);
	for (auto screen : QGuiApplication::screens()) {
		auto screenGeometry = screen->geometry();
		auto intersection = screenGeometry.intersected(rect);
		if (intersection.isEmpty()) {
			continue;
		}

		auto source = intersection.translated(-screenGeometry.topLeft());
		auto grabbed = screen->grabWindow(0, source.x(), source.y(), source.width(), source.height());
		painter.drawPixmap(intersection.topLeft() - rect.topLeft(), grabbed);
	}
	painter.end();

	return composed;
#else
	auto screen = QGuiApplication::primaryScreen();
	auto windowId = QApplication::desktop()->winId();
	auto rectPosition = rect.topLeft();
	return screen->grabWindow(windowId, rectPosition.x(), rectPosition.y(), rect.width(), rect.height());
#endif
}

QPixmap AbstractRectAreaImageGrabber::getScreenshot() const
{
	if (isRectAreaCaptureWithBackground()) {
		return getScreenshotFromBackground();
	} else {
		return getScreenshotFromRect(mCaptureRect);
	}
}

QPixmap AbstractRectAreaImageGrabber::getScreenshotFromBackground() const
{
	return snippingAreaBackground().copy(mCaptureRect);
}

void AbstractRectAreaImageGrabber::setCaptureRectFromCorrectSource()
{
	switch (captureMode()) {
		case CaptureModes::RectArea:
		case CaptureModes::Scrolling:
			mCaptureRect = selectedSnippingAreaRect();
			break;
		case CaptureModes::LastRectArea:
			mCaptureRect = lastRectArea();
			break;
		case CaptureModes::CurrentScreen:
			mCaptureRect = currentScreenRect();
			break;
		case CaptureModes::ActiveWindow:
			mCaptureRect = activeWindowRect();
			if (mCaptureRect.isNull()) {
				qWarning("ImageGrabber::getActiveWindow: Found no window with focus.");
				mCaptureRect = currentScreenRect();
			}
			break;
        default:
            mCaptureRect = fullScreenRect();
    }
}

bool AbstractRectAreaImageGrabber::isSnippingAreaBackgroundTransparent() const
{
	return !mFreezeImageWhileSnipping;
}

void AbstractRectAreaImageGrabber::prepareGrab()
{
	if (isRectAreaCaptureWithBackground()) {
		openSnippingArea();
	} else {
		grab();
	}
}

void AbstractRectAreaImageGrabber::grab()
{
	setCaptureRectFromCorrectSource();

	if (captureMode() == CaptureModes::Scrolling) {
		startScrollingCapture();
		return;
	}

	CaptureDto capture(getScreenshot());

	if (shouldCaptureCursor()) {
		capture.cursor = getCursorRelativeToScreenshot();
	}
	emit finished(capture);
}

void AbstractRectAreaImageGrabber::startScrollingCapture()
{
	const auto captureRect = mCaptureRect;

	// When the snipping area froze the screen, its background is a pristine
	// screenshot taken before the overlay and its cursor were drawn. Using it
	// as the first frame keeps the selection crosshair out of the result.
	QPixmap initialFrame;
	if (isRectAreaCaptureWithBackground()) {
		initialFrame = getScreenshotFromBackground();
	}

	auto session = new ScrollingCaptureSession(captureRect, [this, captureRect]() {
		return getScreenshotFromRect(captureRect);
	}, initialFrame, mConfig, this);

	connect(session, &ScrollingCaptureSession::finished, this, [this](const QPixmap &result) {
		emit finished(CaptureDto(result));
	});
	connect(session, &ScrollingCaptureSession::canceled, this, &IImageGrabber::canceled);
	session->start();

	// Make sure the application that is visible inside the selected area owns
	// the input focus again before scrolling starts. Otherwise the scroll wheel
	// keeps going to this (now hidden) process until the user clicks the window.
	// This has to happen after the session has shown its toolbar, because
	// showing any window of this process would otherwise reclaim the focus.
	activateWindowAt(captureRect.center());
}

void AbstractRectAreaImageGrabber::activateWindowAt(const QPoint &position)
{
	Q_UNUSED(position)
}

CursorDto AbstractRectAreaImageGrabber::getCursorRelativeToScreenshot() const
{
	auto cursor = getCursorImageWithPositionFromCorrectSource();

    if (mCaptureRect.contains(cursor.position)) {
        cursor.position -= mCaptureRect.topLeft(); // The final cursor is inserted with offset from 0,0
        return cursor;
    } else {
        return {};
    }
}

bool AbstractRectAreaImageGrabber::shouldCaptureCursor() const
{
	return isCaptureCursorEnabled() && captureMode() != CaptureModes::Scrolling && !(captureMode() == CaptureModes::RectArea && isCaptureDelayBelowMin());
}

void AbstractRectAreaImageGrabber::openSnippingArea()
{
	if (isSnippingAreaBackgroundTransparent()) {
		openSnippingAreaWithoutBackground();
	} else {
		auto screenRect = fullScreenRect();
		auto background = getScreenshotFromRect(screenRect);
        storeCursorForPostProcessing(screenRect);
        openSnippingAreaWithBackground(background);
	}
}

void AbstractRectAreaImageGrabber::storeCursorForPostProcessing(const QRect &screenRect)
{
    auto offset = screenRect.topLeft();
    auto cursorWithPosition = getCursorWithPosition();
    cursorWithPosition.position -= offset; // Fix in case left most monitor has negative position
    mStoredCursorImageWithPosition = cursorWithPosition;
}

void AbstractRectAreaImageGrabber::connectSnippingAreaCancel()
{
    connect(mSnippingArea, &AbstractSnippingArea::canceled, this, &AbstractRectAreaImageGrabber::canceled);
}

void AbstractRectAreaImageGrabber::connectSnippingAreaFinish()
{
	disconnectSnippingAreaFinish();

	if (isSnippingAreaBackgroundTransparent()) {
		connect(mSnippingArea, &AbstractSnippingArea::finished, [this]()
		{
			QTimer::singleShot(captureDelay(), this, &AbstractRectAreaImageGrabber::grab);
		});
	} else {
		connect(mSnippingArea, &AbstractSnippingArea::finished, this, &AbstractRectAreaImageGrabber::grab);
	}
}

void AbstractRectAreaImageGrabber::disconnectSnippingAreaFinish()
{
	disconnect(mSnippingArea, &AbstractSnippingArea::finished, nullptr, nullptr);
}

CursorDto AbstractRectAreaImageGrabber::getCursorImageWithPositionFromCorrectSource() const
{
	return isRectAreaCaptureWithBackground() ? mStoredCursorImageWithPosition : getCursorWithPosition();
}

bool AbstractRectAreaImageGrabber::isRectAreaSelectionMode() const
{
	return captureMode() == CaptureModes::RectArea || captureMode() == CaptureModes::Scrolling;
}

bool AbstractRectAreaImageGrabber::isRectAreaCaptureWithBackground() const
{
	return isRectAreaSelectionMode() && !isSnippingAreaBackgroundTransparent();
}

bool AbstractRectAreaImageGrabber::isRectAreaCaptureWithoutBackground() const
{
	return isRectAreaSelectionMode() && isSnippingAreaBackgroundTransparent();
}
