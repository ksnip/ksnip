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

#include "ScrollingImageStitcher.h"

#include <QtGlobal>
#include <QPainter>

#include <cmath>

namespace {
constexpr int kMaxSamples = 48;
constexpr double kMaxMatchDifference = 8.0;

inline double pixelDifference(QRgb first, QRgb second)
{
	return (qAbs(qRed(first) - qRed(second)) +
			qAbs(qGreen(first) - qGreen(second)) +
			qAbs(qBlue(first) - qBlue(second))) / 3.0;
}
}

ScrollingImageStitcher::ScrollingImageStitcher(int maxDimension, int minOverlap) :
	mMaxDimension(maxDimension),
	mMinOverlap(minOverlap)
{
}

void ScrollingImageStitcher::start(const QImage &frame)
{
	mResult = normalize(frame);
	mLastFrame = mResult;
	mAxis = Axis::None;
	mHasResult = !mResult.isNull();
	mReachedLimit = false;
}

bool ScrollingImageStitcher::append(const QImage &frame)
{
	if (!mHasResult) {
		start(frame);
		return mHasResult;
	}

	auto current = normalize(frame);
	if (current.isNull() || current.size() != mLastFrame.size()) {
		return false;
	}

	if (imageDifference(mLastFrame, current) < 0.5) {
		return false;
	}

	auto vertical = mAxis == Axis::Horizontal ? Match{} : findVerticalMatch(mLastFrame, current);
	auto horizontal = mAxis == Axis::Vertical ? Match{} : findHorizontalMatch(mLastFrame, current);

	Match best;
	Axis bestAxis = Axis::None;

	if (vertical.valid && horizontal.valid) {
		if (vertical.difference <= horizontal.difference + 1.0) {
			best = vertical;
			bestAxis = Axis::Vertical;
		} else {
			best = horizontal;
			bestAxis = Axis::Horizontal;
		}
	} else if (vertical.valid) {
		best = vertical;
		bestAxis = Axis::Vertical;
	} else if (horizontal.valid) {
		best = horizontal;
		bestAxis = Axis::Horizontal;
	}

	if (!best.valid || best.difference > kMaxMatchDifference) {
		// No scroll match yet: a transient appearance change in the first
		// captured frame (selection highlight clearing, focus ring, hover
		// state) would otherwise pin the stitcher to that frame forever.
		// Re-baseline while no scroll axis has locked in; once scrolling has
		// started, keep the existing result and wait for a matching frame.
		if (mAxis == Axis::None) {
			mResult = current;
			mLastFrame = current;
		}
		return false;
	}

	if (bestAxis == Axis::Vertical) {
		if (mResult.height() + best.shift > mMaxDimension) {
			mReachedLimit = true;
			return false;
		}
		mResult = appendVertical(mResult, current, best.shift);
	} else {
		if (mResult.width() + best.shift > mMaxDimension) {
			mReachedLimit = true;
			return false;
		}
		mResult = appendHorizontal(mResult, current, best.shift);
	}

	mAxis = bestAxis;
	mLastFrame = current;
	return true;
}

bool ScrollingImageStitcher::hasResult() const
{
	return mHasResult;
}

QImage ScrollingImageStitcher::result() const
{
	return mResult;
}

QSize ScrollingImageStitcher::resultSize() const
{
	return mResult.size();
}

ScrollingImageStitcher::Axis ScrollingImageStitcher::axis() const
{
	return mAxis;
}

bool ScrollingImageStitcher::reachedLimit() const
{
	return mReachedLimit;
}

QImage ScrollingImageStitcher::normalize(const QImage &image)
{
	if (image.isNull()) {
		return {};
	}
	return image.format() == QImage::Format_RGB32 ? image : image.convertToFormat(QImage::Format_RGB32);
}

double ScrollingImageStitcher::imageDifference(const QImage &previous, const QImage &current)
{
	if (previous.size() != current.size()) {
		return 255.0;
	}
	if (previous.width() == 0 || previous.height() == 0) {
		return 0.0;
	}

	const auto rows = qMin(previous.height(), kMaxSamples);
	const auto columns = qMin(previous.width(), kMaxSamples);
	double sum = 0.0;
	int count = 0;

	for (auto rowIndex = 0; rowIndex < rows; ++rowIndex) {
		const auto y = rows == 1 ? 0 : rowIndex * (previous.height() - 1) / (rows - 1);
		const auto previousLine = reinterpret_cast<const QRgb *>(previous.constScanLine(y));
		const auto currentLine = reinterpret_cast<const QRgb *>(current.constScanLine(y));
		for (auto columnIndex = 0; columnIndex < columns; ++columnIndex) {
			const auto x = columns == 1 ? 0 : columnIndex * (previous.width() - 1) / (columns - 1);
			sum += pixelDifference(previousLine[x], currentLine[x]);
			++count;
		}
	}

	return count == 0 ? 0.0 : sum / count;
}

ScrollingImageStitcher::Match ScrollingImageStitcher::findVerticalMatch(const QImage &previous, const QImage &current) const
{
	const auto height = previous.height();
	const auto overlap = qMin(mMinOverlap, height / 2);
	if (height <= overlap) {
		return {};
	}

	const auto staticRowMask = staticRows(previous, current);
	Match best;
	for (auto shift = 1; shift <= height - overlap; ++shift) {
		const auto difference = verticalDifference(previous, current, shift, staticRowMask);
		if (difference >= 254.5) {
			continue;
		}
		if (!best.valid || difference < best.difference - 0.001) {
			best.valid = true;
			best.shift = shift;
			best.difference = difference;
		}
	}
	return best;
}

ScrollingImageStitcher::Match ScrollingImageStitcher::findHorizontalMatch(const QImage &previous, const QImage &current) const
{
	const auto width = previous.width();
	const auto overlap = qMin(mMinOverlap, width / 2);
	if (width <= overlap) {
		return {};
	}

	const auto staticColumnMask = staticColumns(previous, current);
	Match best;
	for (auto shift = 1; shift <= width - overlap; ++shift) {
		const auto difference = horizontalDifference(previous, current, shift, staticColumnMask);
		if (difference >= 254.5) {
			continue;
		}
		if (!best.valid || difference < best.difference - 0.001) {
			best.valid = true;
			best.shift = shift;
			best.difference = difference;
		}
	}
	return best;
}

QVector<bool> ScrollingImageStitcher::staticRows(const QImage &previous, const QImage &current)
{
	QVector<bool> result(previous.height());
	for (auto y = 0; y < previous.height(); ++y) {
		result[y] = rowDifference(previous, current, y) <= 2.0;
	}
	return result;
}

QVector<bool> ScrollingImageStitcher::staticColumns(const QImage &previous, const QImage &current)
{
	QVector<bool> result(previous.width());
	for (auto x = 0; x < previous.width(); ++x) {
		result[x] = columnDifference(previous, current, x) <= 2.0;
	}
	return result;
}

double ScrollingImageStitcher::rowDifference(const QImage &previous, const QImage &current, int y)
{
	const auto width = previous.width();
	const auto columns = qMin(width, kMaxSamples);
	const auto previousLine = reinterpret_cast<const QRgb *>(previous.constScanLine(y));
	const auto currentLine = reinterpret_cast<const QRgb *>(current.constScanLine(y));
	double sum = 0.0;
	for (auto columnIndex = 0; columnIndex < columns; ++columnIndex) {
		const auto x = columns == 1 ? 0 : columnIndex * (width - 1) / (columns - 1);
		sum += pixelDifference(previousLine[x], currentLine[x]);
	}
	return columns == 0 ? 0.0 : sum / columns;
}

double ScrollingImageStitcher::columnDifference(const QImage &previous, const QImage &current, int x)
{
	const auto height = previous.height();
	const auto rows = qMin(height, kMaxSamples);
	double sum = 0.0;
	for (auto rowIndex = 0; rowIndex < rows; ++rowIndex) {
		const auto y = rows == 1 ? 0 : rowIndex * (height - 1) / (rows - 1);
		const auto previousLine = reinterpret_cast<const QRgb *>(previous.constScanLine(y));
		const auto currentLine = reinterpret_cast<const QRgb *>(current.constScanLine(y));
		sum += pixelDifference(previousLine[x], currentLine[x]);
	}
	return rows == 0 ? 0.0 : sum / rows;
}

double ScrollingImageStitcher::verticalDifference(const QImage &previous, const QImage &current, int shift, const QVector<bool> &staticRowMask)
{
	const auto height = previous.height();
	const auto width = previous.width();
	const auto overlap = height - shift;
	if (overlap <= 0 || width <= 0) {
		return 255.0;
	}

	QVector<int> candidates;
	for (auto y = 0; y < overlap; ++y) {
		if (!staticRowMask.at(y) && !staticRowMask.at(y + shift)) {
			candidates.append(y);
		}
	}
	if (candidates.size() < 4) {
		return 255.0;
	}

	const auto rows = qMin(candidates.size(), kMaxSamples);
	const auto columns = qMin(width, kMaxSamples);
	double sum = 0.0;
	int count = 0;

	for (auto rowIndex = 0; rowIndex < rows; ++rowIndex) {
		const auto y = candidates.at(rowIndex * (candidates.size() - 1) / (rows - 1));
		const auto previousLine = reinterpret_cast<const QRgb *>(previous.constScanLine(y + shift));
		const auto currentLine = reinterpret_cast<const QRgb *>(current.constScanLine(y));
		for (auto columnIndex = 0; columnIndex < columns; ++columnIndex) {
			const auto x = columns == 1 ? 0 : columnIndex * (width - 1) / (columns - 1);
			sum += pixelDifference(previousLine[x], currentLine[x]);
			++count;
		}
	}

	return count == 0 ? 255.0 : sum / count;
}

double ScrollingImageStitcher::horizontalDifference(const QImage &previous, const QImage &current, int shift, const QVector<bool> &staticColumnMask)
{
	const auto height = previous.height();
	const auto width = previous.width();
	const auto overlap = width - shift;
	if (overlap <= 0 || height <= 0) {
		return 255.0;
	}

	QVector<int> candidates;
	for (auto x = 0; x < overlap; ++x) {
		if (!staticColumnMask.at(x) && !staticColumnMask.at(x + shift)) {
			candidates.append(x);
		}
	}
	if (candidates.size() < 4) {
		return 255.0;
	}

	const auto rows = qMin(height, kMaxSamples);
	const auto columns = qMin(candidates.size(), kMaxSamples);
	double sum = 0.0;
	int count = 0;

	for (auto rowIndex = 0; rowIndex < rows; ++rowIndex) {
		const auto y = rows == 1 ? 0 : rowIndex * (height - 1) / (rows - 1);
		const auto previousLine = reinterpret_cast<const QRgb *>(previous.constScanLine(y));
		const auto currentLine = reinterpret_cast<const QRgb *>(current.constScanLine(y));
		for (auto columnIndex = 0; columnIndex < columns; ++columnIndex) {
			const auto x = candidates.at(columnIndex * (candidates.size() - 1) / (columns - 1));
			sum += pixelDifference(previousLine[x + shift], currentLine[x]);
			++count;
		}
	}

	return count == 0 ? 255.0 : sum / count;
}

QImage ScrollingImageStitcher::appendVertical(const QImage &result, const QImage &current, int shift)
{
	const auto width = result.width();
	const auto height = result.height();
	const auto newHeight = height + shift;
	QImage stitched(width, newHeight, QImage::Format_RGB32);
	QPainter painter(&stitched);
	painter.drawImage(0, 0, result);
	painter.drawImage(0, height, current.copy(0, current.height() - shift, width, shift));
	painter.end();
	return stitched;
}

QImage ScrollingImageStitcher::appendHorizontal(const QImage &result, const QImage &current, int shift)
{
	const auto width = result.width();
	const auto height = result.height();
	const auto newWidth = width + shift;
	QImage stitched(newWidth, height, QImage::Format_RGB32);
	QPainter painter(&stitched);
	painter.drawImage(0, 0, result);
	painter.drawImage(width, 0, current.copy(current.width() - shift, 0, shift, height));
	painter.end();
	return stitched;
}
