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

#ifndef KSNIP_SCROLLINGCAPTURETOOLBAR_H
#define KSNIP_SCROLLINGCAPTURETOOLBAR_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QColor>
#include <QSharedPointer>

#include "src/backend/config/IConfig.h"

class ScrollingCaptureToolbar : public QWidget
{
	Q_OBJECT
public:
	explicit ScrollingCaptureToolbar(const QSharedPointer<IConfig> &config, QWidget *parent = nullptr);
	~ScrollingCaptureToolbar() override = default;

	void showNear(const QRect &captureRect);
	void setStatus(const QString &status);
	void setPaused(bool paused);

signals:
	void finished() const;
	void canceled() const;
	void pauseToggled(bool paused) const;

protected:
	void paintEvent(QPaintEvent *event) override;

private:
	QLabel *mStatusLabel;
	QPushButton *mPauseButton;
	QPushButton *mDoneButton;
	QPushButton *mCancelButton;
	bool mPaused;
	bool mBorderEnabled;
	QColor mBorderColor;

	void initGui();
};

#endif //KSNIP_SCROLLINGCAPTURETOOLBAR_H
