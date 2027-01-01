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
			app.setPalette(lightFusionPalette());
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

QPalette ThemeHelper::lightFusionPalette()
{
	// QStyle::standardPalette() derives the Fusion palette from the platform
	// color scheme since Qt 6.5, so on a system in dark mode it returns the
	// dark palette and the Light theme would stay dark. Build the light
	// palette explicitly so that Light ignores the system color scheme.
	const QColor backGround(239, 239, 239);
	const QColor light = backGround.lighter(150);
	const QColor mid = backGround.darker(130);
	const QColor midLight = mid.lighter(110);
	const QColor dark = backGround.darker(150);
	const QColor darkDisabled = QColor(209, 209, 209).darker(110);
	const QColor text = Qt::black;
	const QColor highlight(48, 140, 198);
	const QColor disabledText(190, 190, 190);
	const QColor shadow = dark.darker(135);
	const QColor disabledShadow = shadow.lighter(150);
	const QColor disabledHighlight(145, 145, 145);
	QColor placeholder = text;
	placeholder.setAlpha(128);

	QPalette palette(Qt::black, backGround, light, dark, mid, text, Qt::white);
	palette.setBrush(QPalette::Midlight, midLight);
	palette.setBrush(QPalette::Button, backGround);
	palette.setBrush(QPalette::Shadow, shadow);
	palette.setBrush(QPalette::HighlightedText, Qt::white);

	palette.setBrush(QPalette::Disabled, QPalette::Text, disabledText);
	palette.setBrush(QPalette::Disabled, QPalette::WindowText, disabledText);
	palette.setBrush(QPalette::Disabled, QPalette::ButtonText, disabledText);
	palette.setBrush(QPalette::Disabled, QPalette::Base, backGround);
	palette.setBrush(QPalette::Disabled, QPalette::Dark, darkDisabled);
	palette.setBrush(QPalette::Disabled, QPalette::Shadow, disabledShadow);

	palette.setBrush(QPalette::Active, QPalette::Highlight, highlight);
	palette.setBrush(QPalette::Inactive, QPalette::Highlight, highlight);
	palette.setBrush(QPalette::Disabled, QPalette::Highlight, disabledHighlight);

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
	palette.setBrush(QPalette::Active, QPalette::Accent, highlight);
	palette.setBrush(QPalette::Inactive, QPalette::Accent, highlight);
	palette.setBrush(QPalette::Disabled, QPalette::Accent, disabledHighlight);
#endif
	palette.setBrush(QPalette::PlaceholderText, placeholder);

	return palette;
}
