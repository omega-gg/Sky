//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of the tests for Sky kit.

    - GNU Lesser General Public License Usage:
    This file may be used under the terms of the GNU Lesser General Public License version 3 as
    published by the Free Software Foundation and appearing in the LICENSE.md file included in the
    packaging of this file. Please review the following information to ensure the GNU Lesser
    General Public License requirements will be met: https://www.gnu.org/licenses/lgpl.html.

    - Private License Usage:
    Sky kit licensees holding valid private licenses may use this file in accordance with the
    private license agreement provided with the Software or, alternatively, in accordance with the
    terms contained in written agreement between you and Sky kit authors. For further information
    contact us at contact@omega.gg.
*/
//=================================================================================================

// Qt includes
#include <QVideoFrame>
#include <QVideoSink>

// Sk includes
#include <WBarcodeWriter>
#include <WFilterBarcode>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestFilterBarcode
//-------------------------------------------------------------------------------------------------

class TestFilterBarcode : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void properties();

    void mapPointToSource_data();
    void mapPointToSource     ();

    void mapRectToSource_data();
    void mapRectToSource     ();

    void load      ();
    void loadTarget();
    void loadRotate();
    void loadEmpty ();
    void loadError ();

private: // Functions
    // NOTE: A gray frame with a code on its left. It has no code when we have no text.
    QVideoFrame create(const QString & text, QtVideo::Rotation rotation = QtVideo::Rotation::None);

    // NOTE: The filter ignores the frames that come too early, like a camera we send many.
    bool send(const QVideoFrame & frame, const QString & text);

private: // Variables
    QVideoSink * _sink;

    WFilterBarcode * _filter;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QVideoFrame TestFilterBarcode::create(const QString & text, QtVideo::Rotation rotation)
{
    QVideoFrameFormat format(QSize(300, 200), QVideoFrameFormat::Format_Y8);

    format.setRotation(rotation);

    QVideoFrame frame(format);

    if (frame.map(QVideoFrame::WriteOnly) == false) return QVideoFrame();

    uchar * bits = frame.bits(0);

    int length = frame.bytesPerLine(0);

    memset(bits, 255, length * 200);

    if (text.isEmpty() == false)
    {
        QImage image = WBarcodeWriter::write(text, WBarcodeWriter::Text).image.scaled(100, 100);

        for (int y = 0; y < 100; y++)
        {
            memcpy(bits + (y + 50) * length + 20, image.constScanLine(y), 100);
        }
    }

    frame.unmap();

    return frame;
}

bool TestFilterBarcode::send(const QVideoFrame & frame, const QString & text)
{
    QSignalSpy spy(_filter, SIGNAL(loaded(const QString &)));

    QElapsedTimer timer;

    timer.start();

    while (spy.isEmpty() && timer.elapsed() < 1000)
    {
        emit _sink->videoFrameChanged(frame);

        QTest::qWait(10);
    }

    return (spy.count() && spy.first().first().toString() == text);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestFilterBarcode::init()
{
    _sink   = new QVideoSink;
    _filter = new WFilterBarcode;

    _filter->setVideoSink(_sink);
}

void TestFilterBarcode::cleanup()
{
    delete _filter;
    delete _sink;
}

//-------------------------------------------------------------------------------------------------

void TestFilterBarcode::properties()
{
    QCOMPARE(_filter->videoSink(), _sink);

    QCOMPARE(_filter->orientation(), 0);

    QSignalSpy spySink       (_filter, SIGNAL(videoSinkChanged  ()));
    QSignalSpy spyTarget     (_filter, SIGNAL(targetChanged     ()));
    QSignalSpy spyOrientation(_filter, SIGNAL(orientationChanged()));

    for (int i = 0; i < 2; i++)
    {
        _filter->setVideoSink(NULL);

        _filter->setTarget(QRect(1, 2, 3, 4));

        _filter->setOrientation(90);
    }

    QVERIFY(_filter->videoSink() == NULL);

    QCOMPARE(_filter->target(), QRect(1, 2, 3, 4));

    QCOMPARE(_filter->orientation(), 90);

    QCOMPARE(spySink       .count(), 1);
    QCOMPARE(spyTarget     .count(), 1);
    QCOMPARE(spyOrientation.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestFilterBarcode::mapPointToSource_data()
{
    QTest::addColumn<int>   ("orientation");
    QTest::addColumn<QPoint>("result");

    QTest::newRow("0")   <<   0 << QPoint( 50,  50);
    QTest::newRow("90")  <<  90 << QPoint(300,  25);
    QTest::newRow("180") << 180 << QPoint(350, 150);
    QTest::newRow("270") << 270 << QPoint(100, 175);

    QTest::newRow("negative") << -90 << QPoint(100, 175);
    QTest::newRow("turn")     << 450 << QPoint(300,  25);
}

// NOTE: The content is at 10x20 in the item.
void TestFilterBarcode::mapPointToSource()
{
    QFETCH(int,    orientation);
    QFETCH(QPoint, result);

    QCOMPARE(WFilterBarcode::mapPointToSource(QRect( 0,  0, 400, 200),
                                              QRect(10, 20, 800, 400),
                                              QPoint(110, 120), orientation), result);
}

void TestFilterBarcode::mapRectToSource_data()
{
    QTest::addColumn<int>  ("source");
    QTest::addColumn<int>  ("content");
    QTest::addColumn<QRect>("result");

    // NOTE: The width and the height of the source are swapped when it's rotated.
    QTest::newRow("0")  <<  0 <<  0 << QRect(QPoint(100,  50), QPoint(200, 100));
    QTest::newRow("90") << 90 <<  0 << QRect(QPoint( 50, 100), QPoint(100, 200));

    // NOTE: QRect::normalized removes a pixel on each side.
    QTest::newRow("180") << 0 << 180 << QRect(QPoint(201, 101), QPoint(299, 149));
}

void TestFilterBarcode::mapRectToSource()
{
    QFETCH(int,   source);
    QFETCH(int,   content);
    QFETCH(QRect, result);

    QRect rect = WFilterBarcode::mapRectToSource(QRect(0, 0, 400, 200),
                                                 QRect(0, 0, 800, 400),
                                                 QRect(QPoint(200, 100), QPoint(400, 200)),
                                                 source, content);

    QCOMPARE(rect, result);
}

//-------------------------------------------------------------------------------------------------

void TestFilterBarcode::load()
{
    QVERIFY(send(create("a"), "a"));
    QVERIFY(send(create("b"), "b"));
}

void TestFilterBarcode::loadTarget()
{
    _filter->setTarget(QRect(0, 0, 150, 200));

    QVERIFY(send(create("a"), "a"));

    // NOTE: The code is not in the target.
    _filter->setTarget(QRect(150, 0, 150, 200));

    QSignalSpy spy(_filter, SIGNAL(loaded(const QString &)));

    for (int i = 0; i < 25; i++)
    {
        emit _sink->videoFrameChanged(create("a"));

        QTest::qWait(10);
    }

    QCOMPARE(spy.count(), 0);
}

void TestFilterBarcode::loadRotate()
{
    QSignalSpy spy(_filter, SIGNAL(orientationChanged()));

    // NOTE: The target is applied after the rotation.
    _filter->setTarget(QRect(0, 0, 200, 150));

    QVERIFY(send(create("a", QtVideo::Rotation::Clockwise90), "a"));

    QCOMPARE(_filter->orientation(), 90);

    _filter->setTarget(QRect());

    QVERIFY(send(create("a", QtVideo::Rotation::Clockwise180), "a"));

    QCOMPARE(_filter->orientation(), 180);

    QVERIFY(send(create("a", QtVideo::Rotation::Clockwise270), "a"));

    QCOMPARE(_filter->orientation(), 270);

    QCOMPARE(spy.count(), 3);
}

void TestFilterBarcode::loadEmpty()
{
    emit _sink->videoFrameChanged(create(QString()));

    QVERIFY(send(create("a"), "a"));
}

// NOTE: We can't read this frame.
void TestFilterBarcode::loadError()
{
    emit _sink->videoFrameChanged(QVideoFrame());

    // FIXME: The filter waits for the end of a scan that never started.
    QEXPECT_FAIL("", "The filter is stuck", Continue);

    QVERIFY(send(create("a"), "a"));
}

W_TEST(TestFilterBarcode)

#include "TestFilterBarcode.moc"
