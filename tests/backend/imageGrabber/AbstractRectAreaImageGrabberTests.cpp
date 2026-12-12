#include <QtTest>

#include "src/backend/imageGrabber/AbstractRectAreaImageGrabber.h"
#include "tests/mocks/backend/config/ConfigMock.h"
#include "tests/utils/TestRunner.h"

namespace {
class TestSnippingArea : public AbstractSnippingArea
{
public:
	using AbstractSnippingArea::AbstractSnippingArea;

	int openCount = 0;

	QRect selectedRectArea() const override { return {}; }

protected:
	void showSnippingArea() override { ++openCount; }
	void setFullScreen() override {}
	QSizeF getSize() const override { return {}; }
};

class TestRectAreaImageGrabber : public AbstractRectAreaImageGrabber
{
public:
	TestRectAreaImageGrabber(AbstractSnippingArea *snippingArea, const QSharedPointer<IConfig> &config) :
		AbstractRectAreaImageGrabber(snippingArea, config)
	{
		addSupportedCaptureMode(CaptureModes::RectArea);
	}

	QRect fullScreenRect() const override { return QRect(0, 0, 16, 16); }
	QRect activeWindowRect() const override { return {}; }

protected:
	CursorDto getCursorWithPosition() const override { return {}; }
};
}

class AbstractRectAreaImageGrabberTests : public QObject
{
	Q_OBJECT

private slots:
	void GrabImage_Should_UseUpdatedFreezeSetting_When_StartingAnotherCapture();
};

void AbstractRectAreaImageGrabberTests::GrabImage_Should_UseUpdatedFreezeSetting_When_StartingAnotherCapture()
{
	auto config = QSharedPointer<testing::NiceMock<ConfigMock>>::create();
	bool freeze = true;
	ON_CALL(*config, freezeImageWhileSnippingEnabled()).WillByDefault([&freeze] { return freeze; });
	auto snippingArea = new TestSnippingArea(config);
	TestRectAreaImageGrabber grabber(snippingArea, config);

	grabber.grabImage(CaptureModes::RectArea, false, 0);
	freeze = false;
	QTRY_COMPARE(snippingArea->openCount, 1);
	QVERIFY(!snippingArea->testAttribute(Qt::WA_TranslucentBackground));

	grabber.grabImage(CaptureModes::RectArea, false, 0);
	QTRY_COMPARE(snippingArea->openCount, 2);
	QVERIFY(snippingArea->testAttribute(Qt::WA_TranslucentBackground));
}

TEST_MAIN(AbstractRectAreaImageGrabberTests)

#include "AbstractRectAreaImageGrabberTests.moc"
