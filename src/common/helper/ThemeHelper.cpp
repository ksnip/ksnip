/*
 * Copyright (C) 2026 smoke <https://github.com/smoke007>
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

#include "ThemeHelper.h"

#ifdef Q_OS_WIN
#include "WindowsThemeHelper.h"
#endif

#include <QStyle>
#include <QStyleFactory>

void ThemeHelper::apply(Theme theme, const QString &applicationStyle, QApplication &app)
{
	auto effectiveTheme = theme;

#ifdef Q_OS_WIN
	// Windows exposes its application color scheme through the registry, so
	// the System theme can follow the OS dark mode setting here.
	if (theme == Theme::System && WindowsThemeHelper::systemUsesDarkTheme()) {
		effectiveTheme = Theme::Dark;
	}

	// The Windows window frame is drawn by the window manager and does not
	// follow the application palette, so the immersive dark mode attribute has
	// to be set on every top level window explicitly.
	app.installEventFilter(new WindowsThemeHelper(effectiveTheme == Theme::Dark, &app));
#endif

	switch (effectiveTheme) {
		case Theme::Dark:
			app.setStyle(QStyleFactory::create(QLatin1String("Fusion")));
			app.setPalette(darkFusionPalette());
			break;
		case Theme::Light:
			app.setStyle(QStyleFactory::create(QLatin1String("Fusion")));
			app.setPalette(app.style()->standardPalette());
			break;
		default:
			// System theme: keep the platform provided color scheme and the
			// user selected application style.
			app.setStyle(applicationStyle);
			break;
	}
}

QPalette ThemeHelper::darkFusionPalette()
{
	QPalette darkPalette;
	darkPalette.setColor(QPalette::Window, QColor(53, 53, 53));
	darkPalette.setColor(QPalette::WindowText, Qt::white);
	darkPalette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(127, 127, 127));
	darkPalette.setColor(QPalette::Base, QColor(42, 42, 42));
	darkPalette.setColor(QPalette::AlternateBase, QColor(66, 66, 66));
	darkPalette.setColor(QPalette::ToolTipBase, Qt::white);
	darkPalette.setColor(QPalette::ToolTipText, QColor(53, 53, 53));
	darkPalette.setColor(QPalette::Text, Qt::white);
	darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(127, 127, 127));
	darkPalette.setColor(QPalette::Dark, QColor(35, 35, 35));
	darkPalette.setColor(QPalette::Shadow, QColor(20, 20, 20));
	darkPalette.setColor(QPalette::Button, QColor(53, 53, 53));
	darkPalette.setColor(QPalette::ButtonText, Qt::white);
	darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(127, 127, 127));
	darkPalette.setColor(QPalette::BrightText, Qt::red);
	darkPalette.setColor(QPalette::Link, QColor(42, 130, 218));
	darkPalette.setColor(QPalette::Highlight, QColor(42, 130, 218));
	darkPalette.setColor(QPalette::Disabled, QPalette::Highlight, QColor(80, 80, 80));
	darkPalette.setColor(QPalette::HighlightedText, Qt::white);
	darkPalette.setColor(QPalette::Disabled, QPalette::HighlightedText, QColor(127, 127, 127));
	return darkPalette;
}
