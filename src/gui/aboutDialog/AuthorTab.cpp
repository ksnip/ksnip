/*
 * Copyright (C) 2023 Damir Porobic <damir.porobic@gmx.com>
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

#include "AuthorTab.h"

AuthorTab::AuthorTab()
{
	mLayout = new QVBoxLayout();
	mContent = new QLabel();
	mContent->setText(
		           QLatin1String("<b>") + tr("The Authors:") + QLatin1String("</b><br>") +
				   QString::fromUtf8("Damir Porobic ") + createEmailEntry(QString::fromUtf8("damir.porobic@gmx.com")) + QLatin1String("<br>") +
				   QString::fromUtf8("Stefan Comanescu") + createEmailEntry(QString::fromUtf8("fnkabit@gmail.com")) + QLatin1String("<br><br>") +
				   QLatin1String("<b>") + tr("Contributors:") + QLatin1String("</b><br>") +
				   createContributorEntry(QString::fromUtf8("Galileo Sartor"), tr("Snap & Flatpak Support")) +
				   createContributorEntry(QString::fromUtf8("Luis Vásquez"), tr("Spanish Translation"), QString::fromUtf8("lvaskz@protonmail.com")) +
				   createContributorEntry(QString::fromUtf8("Heimen Stoffels"), tr("Dutch Translation"), QString::fromUtf8("vistausss@outlook.com")) +
				   createContributorEntry(QString::fromUtf8("Yury Martynov"), tr("Russian Translation"), QString::fromUtf8("email@linxon.ru")) +
				   createContributorEntry(QString::fromUtf8("Allan Nordhøy"), tr("Norwegian Bokmål Translation"), QString::fromUtf8("epost@anotheragency.no")) +
				   createContributorEntry(QString::fromUtf8("4goodapp"), tr("French Translation")) +
				   createContributorEntry(QString::fromUtf8("epsiloneridani"), tr("Polish Translation")) +
				   createContributorEntry(QString::fromUtf8("YAMADA Shinichirou, maboroshin"), tr("Japanese Translation")) +
				   createContributorEntry(QString::fromUtf8("Milo Ivir, milotype"), tr("Croatian Translation"), QString::fromUtf8("mail@milotype.de"))
	);
	mContent->setTextFormat(Qt::RichText);
	mContent->setTextInteractionFlags(Qt::TextBrowserInteraction);
	mContent->setOpenExternalLinks(true);

	mLayout->addWidget(mContent);

	setLayout(mLayout);
}

AuthorTab::~AuthorTab()
{
	delete mLayout;
	delete mContent;
}

QString AuthorTab::createContributorEntry(const QString &name, const QString &role, const QString &email) const
{
	auto baseEntry = name + QLatin1String(" - ") + role;
	if(!email.isEmpty()) {
		baseEntry +=  QLatin1String(" ") + createEmailEntry(email);
	}
	return baseEntry + QLatin1String("<br>");
}

QString AuthorTab::createEmailEntry(const QString &email)
{
	return QLatin1String("(<a href=\"mailto:") + email + QLatin1String(R"(" target="_top">Email</a>))");
}
