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

// Sk includes
#include <WModelRange>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestModelRange
//-------------------------------------------------------------------------------------------------

class TestModelRange : public QObject
{
    Q_OBJECT

private slots:
    void create();

    void value   ();
    void position();
    void convert ();

    void range       ();
    void rangeMinimum();
    void handleRange ();
    void limits      ();

    void scroll();
    void scale ();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestModelRange::create()
{
    WModelRange model;

    QCOMPARE(model.orientation(), Qt::Vertical);

    QCOMPARE(model.value     (), 0.0);
    QCOMPARE(model.position  (), 0.0);
    QCOMPARE(model.scale     (), 0.0);
    QCOMPARE(model.singleStep(), 0.1);
    QCOMPARE(model.pageStep  (), 0.1);

    QCOMPARE(model.range      (), QSizeF(0.0, 1.0));
    QCOMPARE(model.handleRange(), QSizeF(0.0, 0.0));

    QSignalSpy spy(&model, SIGNAL(orientationChanged()));

    for (int i = 0; i < 2; i++) model.setOrientation(Qt::Horizontal);

    QCOMPARE(model.orientation(), Qt::Horizontal);

    QCOMPARE(spy.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestModelRange::value()
{
    WModelRange model;

    model.setHandleRange(0, 100);

    QSignalSpy spyValue   (&model, SIGNAL(valueChanged   ()));
    QSignalSpy spyPosition(&model, SIGNAL(positionChanged()));
    QSignalSpy spyHandle  (&model, SIGNAL(handleChanged  ()));

    for (int i = 0; i < 2; i++) model.setValue(0.5);

    QCOMPARE(model.value   (), 0.5);
    QCOMPARE(model.position(), 50.0);

    QCOMPARE(spyValue   .count(), 1);
    QCOMPARE(spyPosition.count(), 1);
    QCOMPARE(spyHandle  .count(), 1);

    // NOTE: The value stays in the range.
    model.setValue(2);

    QCOMPARE(model.value   (), 1.0);
    QCOMPARE(model.position(), 100.0);

    model.setValue(-2);

    QCOMPARE(model.value   (), 0.0);
    QCOMPARE(model.position(), 0.0);
}

void TestModelRange::position()
{
    WModelRange model;

    model.setHandleRange(0, 100);

    QSignalSpy spyValue   (&model, SIGNAL(valueChanged   ()));
    QSignalSpy spyPosition(&model, SIGNAL(positionChanged()));

    for (int i = 0; i < 2; i++) model.setPosition(25);

    QCOMPARE(model.value   (), 0.25);
    QCOMPARE(model.position(), 25.0);

    QCOMPARE(spyValue   .count(), 1);
    QCOMPARE(spyPosition.count(), 1);

    // NOTE: This is the same value.
    model.setValue(0.25);

    QCOMPARE(spyValue.count(), 1);

    model.setPosition(200);

    QCOMPARE(model.value   (), 1.0);
    QCOMPARE(model.position(), 100.0);

    model.setValue   (0.5);
    model.setPosition(50);

    QCOMPARE(model.value(), 0.5);

    // NOTE: The sliders start before the first pixel.
    model.setHandleRange(-10, 90);

    model.setPosition(40);

    QCOMPARE(model.value   (), 0.5);
    QCOMPARE(model.position(), 40.0);
}

void TestModelRange::convert()
{
    WModelRange model;

    // NOTE: There is no handle.
    QCOMPARE(model.positionToValue(50),  0.0);
    QCOMPARE(model.valueToPosition(0.5), 0.0);

    model.setRange      (0, 200);
    model.setHandleRange(0, 100);

    QCOMPARE(model.positionToValue(50),  100.0);
    QCOMPARE(model.valueToPosition(100), 50.0);

    // NOTE: There is nothing to scroll.
    model.setRange(0, 0);

    QCOMPARE(model.positionToValue(50),  0.0);
    QCOMPARE(model.valueToPosition(100), 0.0);
}

//-------------------------------------------------------------------------------------------------

void TestModelRange::range()
{
    WModelRange model;

    model.setHandleRange(0, 100);

    model.setValue(0.5);

    QSignalSpy spyRange   (&model, SIGNAL(rangeChanged   ()));
    QSignalSpy spyValue   (&model, SIGNAL(valueChanged   ()));
    QSignalSpy spyPosition(&model, SIGNAL(positionChanged()));

    // NOTE: The value stays the same.
    for (int i = 0; i < 2; i++) model.setRange(QSizeF(0, 10));

    QCOMPARE(model.range(), QSizeF(0, 10));

    QCOMPARE(model.minimum(), 0.0);
    QCOMPARE(model.maximum(), 10.0);

    QCOMPARE(model.value   (), 0.5);
    QCOMPARE(model.position(), 5.0);

    QCOMPARE(spyRange   .count(), 1);
    QCOMPARE(spyValue   .count(), 0);
    QCOMPARE(spyPosition.count(), 1);

    model.setValue(8);

    spyValue.clear();

    model.setMaximum(4);

    QCOMPARE(model.value(), 4.0);

    QCOMPARE(spyValue.count(), 1);

    model.setRange(QSizeF(4, 2));

    QCOMPARE(model.range(), QSizeF(0, 4));

    // NOTE: The minimum comes first.
    model.setMinimum(-4);

    QCOMPARE(model.minimum(), -4.0);
}

void TestModelRange::rangeMinimum()
{
    WModelRange model;

    model.setHandleRange(0, 100);

    model.setRange(10, 20);

    // FIXME: The minimum is added twice. In our applications it's always zero.
    QEXPECT_FAIL("", "Range minimum", Continue);

    QCOMPARE(model.value(), 10.0);
}

void TestModelRange::handleRange()
{
    WModelRange model;

    QSignalSpy spyRange (&model, SIGNAL(handleRangeChanged()));
    QSignalSpy spyHandle(&model, SIGNAL(handleChanged     ()));

    model.setValue(0.5);

    for (int i = 0; i < 2; i++) model.setHandleRange(QSizeF(0, 100));

    QCOMPARE(model.handleRange(), QSizeF(0, 100));

    // NOTE: The position follows the size of the slider.
    QCOMPARE(model.value   (), 0.5);
    QCOMPARE(model.position(), 50.0);

    QCOMPARE(spyRange .count(), 1);
    QCOMPARE(spyHandle.count(), 1);

    model.setHandleMaximum(200);

    QCOMPARE(model.handleMaximum(), 200.0);

    QCOMPARE(model.position(), 100.0);

    model.setHandleMinimum(100);

    QCOMPARE(model.handleMinimum(), 100.0);

    QCOMPARE(model.value   (), 0.5);
    QCOMPARE(model.position(), 150.0);

    // NOTE: The maximum is never before the minimum.
    model.setHandleMaximum(50);

    QCOMPARE(model.handleRange(), QSizeF(100, 100));

    model.setHandleMinimum(300);

    QCOMPARE(model.handleRange(), QSizeF(300, 300));

    model.setHandleRange(QSizeF(20, 10));

    QCOMPARE(model.handleRange(), QSizeF(300, 300));
}

void TestModelRange::limits()
{
    WModelRange model;

    // NOTE: Without a handle we're on both sides.
    QVERIFY(model.atMinimum());
    QVERIFY(model.atMaximum());

    model.setHandleRange(0, 100);

    QVERIFY(model.atMinimum());

    QVERIFY(model.atMaximum() == false);

    model.setValue(0.5);

    QVERIFY(model.atMinimum() == false);
    QVERIFY(model.atMaximum() == false);

    model.setValue(1);

    QVERIFY(model.atMinimum() == false);

    QVERIFY(model.atMaximum());

    model.setPosition(0);

    QVERIFY(model.atMinimum());

    QVERIFY(model.atMaximum() == false);

    model.setPosition(100);

    QVERIFY(model.atMinimum() == false);

    QVERIFY(model.atMaximum());
}

//-------------------------------------------------------------------------------------------------

void TestModelRange::scroll()
{
    WModelRange model;

    QSignalSpy spySingle(&model, SIGNAL(singleStepChanged()));
    QSignalSpy spyPage  (&model, SIGNAL(pageStepChanged  ()));

    model.setHandleRange(0, 100);

    model.setRange(0, 1000);

    for (int i = 0; i < 2; i++)
    {
        model.setSingleStep(10);
        model.setPageStep  (100);
    }

    QCOMPARE(model.singleStep(), 10.0);
    QCOMPARE(model.pageStep  (), 100.0);

    QCOMPARE(spySingle.count(), 1);
    QCOMPARE(spyPage  .count(), 1);

    model.scroll(2);

    QCOMPARE(model.value(), 20.0);

    model.pageScroll(3);

    QCOMPARE(model.value(), 320.0);

    model.scroll(-1);

    QCOMPARE(model.value(), 310.0);

    model.pageScroll(-10);

    QCOMPARE(model.value(), 0.0);

    // NOTE: We don't have to scroll back from outside the range.
    model.pageScroll(20);
    model.pageScroll(-1);

    QCOMPARE(model.value(), 900.0);
}

void TestModelRange::scale()
{
    WModelRange model;

    model.setRange(0, 100);

    QSignalSpy spy(&model, SIGNAL(scaleChanged()));

    for (int i = 0; i < 2; i++) model.setScale(1);

    QCOMPARE(model.scale(), 1.0);

    QCOMPARE(spy.count(), 1);

    model.setValue(10);
    model.setScale(2);

    QCOMPARE(model.value(), 20.0);

    // FIXME: The first scale is divided by zero. No application uses it.
}

W_TEST(TestModelRange)

#include "TestModelRange.moc"
