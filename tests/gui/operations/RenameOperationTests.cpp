#include "RenameOperationTests.h"

#include "src/gui/operations/RenameOperation.h"

#include "tests/utils/TestRunner.h"
#include "tests/mocks/gui/NotificationServiceMock.h"
#include "tests/mocks/backend/config/ConfigMock.h"

void RenameOperationTests::init()
{
	mWorkingDirectory = QDir::currentPath();
	mDirectory.reset(new QTemporaryDir);
	QVERIFY(mDirectory->isValid());
	QVERIFY(QDir::setCurrent(mDirectory->path()));
}

void RenameOperationTests::cleanup()
{
	QDir::setCurrent(mWorkingDirectory);
	mDirectory.reset();
}

void RenameOperationTests::Execute_Should_RenameImage_When_DirectoryHasSameNameAsImage()
{
	// arrange
	auto path = mDirectory->filePath(QStringLiteral("shot/shot.png"));
	auto expected = mDirectory->filePath(QStringLiteral("shot/final.png"));
	createFile(path);

	// act
	auto result = rename(path, QStringLiteral("final"));

	// assert
	QCOMPARE(result.isSuccessful, true);
	QCOMPARE(result.path, expected);
	QCOMPARE(QFile::exists(path), false);
	QCOMPARE(QFile::exists(expected), true);
}

void RenameOperationTests::Execute_Should_RenameImage_When_FormatHasSameNameAsImage()
{
	// arrange
	auto path = mDirectory->filePath(QStringLiteral("images/p.png"));
	auto expected = mDirectory->filePath(QStringLiteral("images/final.png"));
	createFile(path);

	// act
	auto result = rename(path, QStringLiteral("final"));

	// assert
	QCOMPARE(result.isSuccessful, true);
	QCOMPARE(result.path, expected);
	QCOMPARE(QFile::exists(path), false);
	QCOMPARE(QFile::exists(expected), true);
}

void RenameOperationTests::Execute_Should_KeepImageInDirectory_When_PathHasNativeSeparators()
{
	// arrange
	auto path = QDir::toNativeSeparators(mDirectory->filePath(QStringLiteral("images/shot.png")));
	auto expected = QDir::toNativeSeparators(mDirectory->filePath(QStringLiteral("images/final.png")));
	createFile(path);

	// act
	auto result = rename(path, QStringLiteral("final"));

	// assert
	QCOMPARE(result.isSuccessful, true);
	QCOMPARE(result.path, expected);
	QCOMPARE(QFile::exists(path), false);
	QCOMPARE(QFile::exists(expected), true);
}

void RenameOperationTests::Execute_Should_RenameImage_When_PathIsOnlyFilename()
{
	// arrange
	auto path = QStringLiteral("shot.png");
	auto expected = QStringLiteral("final.png");
	createFile(path);

	// act
	auto result = rename(path, QStringLiteral("final"));

	// assert
	QCOMPARE(result.isSuccessful, true);
	QCOMPARE(result.path, expected);
	QCOMPARE(QFile::exists(path), false);
	QCOMPARE(QFile::exists(expected), true);
}

void RenameOperationTests::createFile(const QString &path)
{
	QVERIFY(QDir().mkpath(QFileInfo(path).path()));
	QFile file(path);
	QVERIFY(file.open(QIODevice::WriteOnly));
}

RenameResultDto RenameOperationTests::rename(const QString &path, const QString &newFilename)
{
	auto notificationServiceMock = QSharedPointer<NotificationServiceMock>(new NotificationServiceMock);
	auto configMock = QSharedPointer<ConfigMock>(new ConfigMock);

	EXPECT_CALL(*configMock, trayIconNotificationsEnabled()).WillRepeatedly(testing::Return(false));

	QTimer::singleShot(0, [newFilename]() {
		auto dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
		QVERIFY(dialog != nullptr);
		dialog->setTextValue(newFilename);
		dialog->accept();
	});

	RenameOperation operation(path, QString(), notificationServiceMock, configMock, nullptr);
	return operation.execute();
}

TEST_MAIN(RenameOperationTests)
