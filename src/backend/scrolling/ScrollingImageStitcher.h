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

#ifndef KSNIP_SCROLLINGIMAGESTITCHER_H
#define KSNIP_SCROLLINGIMAGESTITCHER_H

#include <QImage>
#include <QSize>
#include <QVector>

class ScrollingImageStitcher
{
public:
	enum class Axis {
		None,
		Vertical,
		Horizontal
	};

	explicit ScrollingImageStitcher(int maxDimension = 20000, int minOverlap = 24);

	void start(const QImage &frame);
	bool append(const QImage &frame);

	bool hasResult() const;
	QImage result() const;
	QSize resultSize() const;
	Axis axis() const;
	bool reachedLimit() const;

private:
	struct Match {
		bool valid = false;
		int shift = 0;
		double score = 1000.0;
		double quality = 0.0;
	};

	QImage mResult;
	QImage mLastFrame;
	Axis mAxis = Axis::None;
	bool mHasResult = false;
	bool mReachedLimit = false;
	int mMaxDimension;
	int mMinOverlap;

	static QImage normalize(const QImage &image);
	static double imageDifference(const QImage &previous, const QImage &current);
	static QVector<int> collectEvidence(const QImage &previous, const QImage &current);
	Match findMatch(const QImage &previous, const QImage &current, const QVector<int> &evidence, bool vertical) const;
	static QImage appendVertical(const QImage &result, const QImage &current, int shift);
	static QImage appendHorizontal(const QImage &result, const QImage &current, int shift);
};

#endif //KSNIP_SCROLLINGIMAGESTITCHER_H
