#ifndef KSNIP_RENAMEOPERATIONTESTS_H
#define KSNIP_RENAMEOPERATIONTESTS_H

#include <QtTest>

#include "src/common/dtos/RenameResultDto.h"

class RenameOperationTests : public QObject
{
	Q_OBJECT
private slots:
	void init();
	void cleanup();
	void Execute_Should_RenameImage_When_DirectoryHasSameNameAsImage();
	void Execute_Should_RenameImage_When_FormatHasSameNameAsImage();
	void Execute_Should_KeepImageInDirectory_When_PathHasNativeSeparators();
	void Execute_Should_RenameImage_When_PathIsOnlyFilename();

private:
	QString mWorkingDirectory;
	QScopedPointer<QTemporaryDir> mDirectory;

	static void createFile(const QString &path);
	static RenameResultDto rename(const QString &path, const QString &newFilename);
};

#endif //KSNIP_RENAMEOPERATIONTESTS_H
