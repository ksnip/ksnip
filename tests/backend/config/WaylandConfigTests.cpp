// SPDX-License-Identifier: GPL-2.0-or-later

#include <QTemporaryDir>
#include <QTest>
#include <QSettings>
#include <QCoreApplication>

#include "src/backend/config/WaylandConfig.h"

namespace
{
class PlatformStub : public IPlatformChecker
{
public:
	bool gnome = false;
	bool snap = false;
	int version = -1;

	bool isX11() override { return false; }
	bool isWayland() override { return true; }
	bool isNativeWayland() override { return true; }
	bool isKde() override { return !gnome; }
	bool isGnome() override { return gnome; }
	bool isSnap() override { return snap; }
	int gnomeVersion() override { return version; }
};
}

class WaylandConfigTests : public QObject
{
	Q_OBJECT

private:
	QTemporaryDir mSettingsDir;

private slots:
	void initTestCase()
	{
		QVERIFY(mSettingsDir.isValid());
		QCoreApplication::setOrganizationName(QLatin1String("ksnip-tests"));
		QCoreApplication::setApplicationName(QLatin1String("wayland-config"));
		QSettings::setDefaultFormat(QSettings::IniFormat);
		QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, mSettingsDir.path());
		QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, mSettingsDir.path());
	}

	void ForceGenericWaylandEnabled_Should_RespectPortalRequirement_data()
	{
		QTest::addColumn<bool>("gnome");
		QTest::addColumn<bool>("snap");
		QTest::addColumn<int>("version");
		QTest::addColumn<bool>("preference");
		QTest::addColumn<bool>("forced");

		QTest::newRow("gnome-unknown") << true << false << -1 << false << true;
		QTest::newRow("gnome-41") << true << false << 41 << false << true;
		QTest::newRow("gnome-50") << true << false << 50 << false << true;
		QTest::newRow("gnome-40") << true << false << 40 << false << false;
		QTest::newRow("gnome-40-user-opt-in") << true << false << 40 << true << false;
		QTest::newRow("kde-unknown") << false << false << -1 << false << false;
		QTest::newRow("kde-with-gnome-installed") << false << false << 50 << false << false;
		QTest::newRow("kde-user-opt-in") << false << false << -1 << true << false;
		QTest::newRow("snap") << false << true << -1 << false << true;
		QTest::newRow("snap-old-gnome") << true << true << 40 << false << true;
	}

	void ForceGenericWaylandEnabled_Should_RespectPortalRequirement()
	{
		QFETCH(bool, gnome);
		QFETCH(bool, snap);
		QFETCH(int, version);
		QFETCH(bool, preference);
		QFETCH(bool, forced);

		QSettings settings;
		settings.setValue(ConfigOptions::forceGenericWaylandEnabledString(), preference);
		settings.sync();

		auto platform = QSharedPointer<PlatformStub>::create();
		platform->gnome = gnome;
		platform->snap = snap;
		platform->version = version;
		WaylandConfig config(QSharedPointer<IDirectoryPathProvider>(), platform);

		// The injector uses this getter to choose the runtime grabber.
		QCOMPARE(config.forceGenericWaylandEnabled(), forced || preference);
		// The settings UI must also not let a user turn off a required portal.
		QCOMPARE(config.isForceGenericWaylandEnabledReadOnly(), forced);
	}
};

QTEST_GUILESS_MAIN(WaylandConfigTests)
#include "WaylandConfigTests.moc"
