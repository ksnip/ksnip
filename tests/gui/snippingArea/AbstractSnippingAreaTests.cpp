#include <QtTest>

#include "src/gui/snippingArea/AbstractSnippingArea.h"
#include "tests/mocks/backend/config/ConfigMock.h"
#include "tests/utils/TestRunner.h"

namespace {
class TestSnippingArea : public AbstractSnippingArea
{
public:
	using AbstractSnippingArea::AbstractSnippingArea;

	QRect selectedRectArea() const override { return getCaptureArea(); }

protected:
	void setFullScreen() override { resize(2560, 1440); }
	QSizeF getSize() const override { return size(); }
	void grabKeyboardFocus() override {}
};
}

class AbstractSnippingAreaTests : public QObject
{
	Q_OBJECT

private slots:
	void Selection_Should_IncludeBothPixels_When_Dragging_data();
	void Selection_Should_IncludeBothPixels_When_Dragging();
};

void AbstractSnippingAreaTests::Selection_Should_IncludeBothPixels_When_Dragging_data()
{
	QTest::addColumn<QPointF>("start");
	QTest::addColumn<QPointF>("end");
	QTest::addColumn<QRect>("expected");

	QTest::newRow("screen corners") << QPointF(0, 0) << QPointF(2559, 1439) << QRect(0, 0, 2560, 1440);
	QTest::newRow("reverse") << QPointF(39, 29) << QPointF(10, 20) << QRect(10, 20, 30, 10);
	QTest::newRow("bottom left to top right") << QPointF(10, 29) << QPointF(39, 20) << QRect(10, 20, 30, 10);
	QTest::newRow("top right to bottom left") << QPointF(39, 20) << QPointF(10, 29) << QRect(10, 20, 30, 10);
	QTest::newRow("single row") << QPointF(11, 20) << QPointF(10, 20) << QRect(10, 20, 2, 1);
	QTest::newRow("single column") << QPointF(10, 20) << QPointF(10, 21) << QRect(10, 20, 1, 2);
	QTest::newRow("fractional positions") << QPointF(10.5, 20.5) << QPointF(39.5, 29.5) << QRect(10, 20, 30, 10);
	QTest::newRow("rounded edge") << QPointF(2560, 1440) << QPointF(0, 0) << QRect(0, 0, 2560, 1440);
}

void AbstractSnippingAreaTests::Selection_Should_IncludeBothPixels_When_Dragging()
{
	QFETCH(QPointF, start);
	QFETCH(QPointF, end);
	QFETCH(QRect, expected);

	auto config = QSharedPointer<testing::NiceMock<ConfigMock>>::create();
	TestSnippingArea area(config);
	area.showWithoutBackground();

	QMouseEvent press(QEvent::MouseButtonPress, start, start, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
	QMouseEvent move(QEvent::MouseMove, end, end, Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
	QMouseEvent release(QEvent::MouseButtonRelease, end, end, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
	QApplication::sendEvent(&area, &press);
	QApplication::sendEvent(&area, &move);
	QApplication::sendEvent(&area, &release);

	QCOMPARE(area.selectedRectArea(), expected);
}

TEST_MAIN(AbstractSnippingAreaTests)

#include "AbstractSnippingAreaTests.moc"
