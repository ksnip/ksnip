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
constexpr int kMaxSamples = 4096;
constexpr double kChangeThreshold = 16.0;
constexpr double kTextureThreshold = 12.0;
constexpr double kBadPixelDifference = 24.0;
constexpr double kMaxUnexplained = 0.25;
constexpr int kMinEvidence = 24;

inline double pixelDifference(QRgb first, QRgb second)
{
	return (qAbs(qRed(first) - qRed(second)) +
			qAbs(qGreen(first) - qGreen(second)) +
			qAbs(qBlue(first) - qBlue(second))) / 3.0;
}

struct ShiftScore {
	bool valid = false;
	int shift = 0;
	double mean = 255.0;
	double unexplained = 1.0;
	double score = 1000.0;
	int evidence = 0;
	int explained = 0;
	int bad = 0;
	double quality = 0.0;
};

inline double qualityOf(int explained, int bad)
{
	return static_cast<double>(explained) - 4.0 * bad;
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

	// Only consider pixels that actually changed between the two frames and
	// have some local contrast. Scoring blank or uniform areas lets a wrong
	// shift look almost as good as the true one, especially on sparse pages.
	auto evidence = collectEvidence(mLastFrame, current);

	auto vertical = mAxis == Axis::Horizontal ? Match{} : findMatch(mLastFrame, current, evidence, true);
	auto horizontal = mAxis == Axis::Vertical ? Match{} : findMatch(mLastFrame, current, evidence, false);

	Match best;
	Axis bestAxis = Axis::None;
	if (vertical.valid && horizontal.valid) {
		// Sparse or repetitive content can produce an accidental horizontal
		// match, so only prefer horizontal when it explains clearly more of
		// the changed content than the vertical candidate.
		if (horizontal.quality > vertical.quality * 1.2 + 10.0) {
			best = horizontal;
			bestAxis = Axis::Horizontal;
		} else {
			best = vertical;
			bestAxis = Axis::Vertical;
		}
	} else if (vertical.valid) {
		best = vertical;
		bestAxis = Axis::Vertical;
	} else if (horizontal.valid) {
		best = horizontal;
		bestAxis = Axis::Horizontal;
	}

	if (!best.valid) {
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

	const auto rows = qMin(previous.height(), 48);
	const auto columns = qMin(previous.width(), 48);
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

QVector<int> ScrollingImageStitcher::collectEvidence(const QImage &previous, const QImage &current)
{
	QVector<int> points;
	const int width = current.width();
	const int height = current.height();
	for (int y = 0; y < height; ++y) {
		const auto currentLine = reinterpret_cast<const QRgb *>(current.constScanLine(y));
		const auto previousLine = reinterpret_cast<const QRgb *>(previous.constScanLine(y));
		const auto nextLine = y + 1 < height ? reinterpret_cast<const QRgb *>(current.constScanLine(y + 1)) : nullptr;
		for (int x = 0; x < width; ++x) {
			if (pixelDifference(currentLine[x], previousLine[x]) <= kChangeThreshold) {
				continue;
			}
			bool textured = false;
			if (x + 1 < width) {
				textured = pixelDifference(currentLine[x], currentLine[x + 1]) > kTextureThreshold;
			}
			if (!textured && nextLine != nullptr) {
				textured = pixelDifference(currentLine[x], nextLine[x]) > kTextureThreshold;
			}
			if (textured) {
				points.append(y * width + x);
			}
		}
	}
	if (points.size() > kMaxSamples) {
		QVector<int> sampled;
		sampled.reserve(kMaxSamples);
		for (int i = 0; i < kMaxSamples; ++i) {
			const auto index = static_cast<int>(static_cast<qint64>(i) * points.size() / kMaxSamples);
			sampled.append(points.at(index));
		}
		points = sampled;
	}
	return points;
}

ScrollingImageStitcher::Match ScrollingImageStitcher::findMatch(const QImage &previous, const QImage &current,
																const QVector<int> &evidence, bool vertical) const
{
	const int width = current.width();
	const int height = current.height();
	const int dimension = vertical ? height : width;
	const int minOverlap = qMin(mMinOverlap, dimension / 2);
	if (dimension <= minOverlap) {
		return {};
	}

	ShiftScore best;
	for (int shift = 1; shift <= dimension - minOverlap; ++shift) {
		const int limit = dimension - shift;
		double sum = 0.0;
		int count = 0;
		int bad = 0;
		for (int index : evidence) {
			const int y = index / width;
			const int x = index % width;
			double difference;
			if (vertical) {
				if (y >= limit) {
					continue;
				}
				const auto currentLine = reinterpret_cast<const QRgb *>(current.constScanLine(y));
				const auto previousLine = reinterpret_cast<const QRgb *>(previous.constScanLine(y + shift));
				difference = pixelDifference(currentLine[x], previousLine[x]);
			} else {
				if (x >= limit) {
					continue;
				}
				const auto currentLine = reinterpret_cast<const QRgb *>(current.constScanLine(y));
				const auto previousLine = reinterpret_cast<const QRgb *>(previous.constScanLine(y));
				difference = pixelDifference(currentLine[x], previousLine[x + shift]);
			}
			sum += difference;
			if (difference > kBadPixelDifference) {
				++bad;
			}
			++count;
		}
		if (count < kMinEvidence) {
			continue;
		}
		ShiftScore candidate;
		candidate.shift = shift;
		candidate.evidence = count;
		candidate.mean = sum / count;
		candidate.unexplained = static_cast<double>(bad) / count;
		candidate.score = candidate.unexplained * 100.0 + candidate.mean;
		candidate.valid = candidate.unexplained <= kMaxUnexplained;
		candidate.explained = count - bad;
		candidate.bad = bad;
		candidate.quality = qualityOf(candidate.explained, candidate.bad);
		// Among valid shifts prefer the one that explains the most changed
		// pixels (with a penalty for unexplained ones). A near-perfect score
		// over a tiny overlap must not beat a slightly noisier match that
		// explains the bulk of the frame.
		if (candidate.valid &&
			(!best.valid || candidate.quality > best.quality + 1.0 ||
			 (std::abs(candidate.quality - best.quality) <= 1.0 && candidate.explained > best.explained))) {
			best = candidate;
		}
	}

	Match match;
	match.valid = best.valid;
	match.shift = best.shift;
	match.score = best.score;
	match.quality = best.quality;
	return match;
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
