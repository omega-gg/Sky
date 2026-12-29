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
#include <WImageFilterMask>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestImageFilterMask
//-------------------------------------------------------------------------------------------------

class TestImageFilterMask : public QObject
{
    Q_OBJECT

private slots:
    void create();

    void filter_data();
    void filter     ();

    void checkSize();
    void change   ();
    void maxCache ();

    void benchFilter();

private: // Functions
    QImage getImage(int size) const;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QImage TestImageFilterMask::getImage(int size) const
{
    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);

    image.fill(Qt::red);

    return image;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestImageFilterMask::create()
{
    WImageFilterMask filter;

    QCOMPARE(filter.width    (), 32);
    QCOMPARE(filter.height   (), 32);
    QCOMPARE(filter.radius   (), 8);
    QCOMPARE(filter.maxCache (), 10);
    QCOMPARE(filter.checkSize(), false);

    QSignalSpy spyWidth (&filter, SIGNAL(widthChanged    ()));
    QSignalSpy spyHeight(&filter, SIGNAL(heightChanged   ()));
    QSignalSpy spyRadius(&filter, SIGNAL(radiusChanged   ()));
    QSignalSpy spyCheck (&filter, SIGNAL(checkSizeChanged()));

    for (int i = 0; i < 2; i++)
    {
        filter.setWidth    (16);
        filter.setHeight   (17);
        filter.setCheckSize(true);
    }

    QCOMPARE(filter.width    (), 16);
    QCOMPARE(filter.height   (), 17);
    QCOMPARE(filter.checkSize(), true);

    QCOMPARE(spyWidth .count(), 1);
    QCOMPARE(spyHeight.count(), 1);
    QCOMPARE(spyCheck .count(), 1);

    for (int i = 0; i < 2; i++) filter.setRadius(4);

    QCOMPARE(filter.radius(), 4);

    // FIXME: The radius emits widthChanged.
    QEXPECT_FAIL("", "The radius emits the wrong signal", Continue);

    QCOMPARE(spyRadius.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestImageFilterMask::filter_data()
{
    QTest::addColumn<int>("size");
    QTest::addColumn<qreal>("ratio");

    // NOTE: The first pixel of the mask, it's centered in the image.
    QTest::addColumn<int>("start");

    QTest::newRow("same")   << 32 << 1.0 << 0;
    QTest::newRow("larger") << 64 << 1.0 << 16;
    QTest::newRow("ratio")  << 64 << 2.0 << 0;
}

void TestImageFilterMask::filter()
{
    QFETCH(int,   size);
    QFETCH(qreal, ratio);

    QFETCH(int, start);

    WImageFilterMask filter;

    // NOTE: The second time we reuse the mask.
    for (int i = 0; i < 2; i++)
    {
        QImage image = getImage(size);

        QVERIFY(filter.applyFilter(&image, ratio));

        int center = size / 2;

        QCOMPARE(image.pixelColor(center, center), QColor(Qt::red));

        QCOMPARE(image.pixelColor(start + 1,        center).alpha(), 255);
        QCOMPARE(image.pixelColor(size - start - 2, center).alpha(), 255);

        QCOMPARE(image.pixelColor(start,            start)           .alpha(), 0);
        QCOMPARE(image.pixelColor(size - start - 1, size - start - 1).alpha(), 0);

        if (start) QCOMPARE(image.pixelColor(start - 2, center).alpha(), 0);
    }
}

//-------------------------------------------------------------------------------------------------

void TestImageFilterMask::checkSize()
{
    WImageFilterMask filter;

    filter.setCheckSize(true);

    QImage image = getImage(64);

    QCOMPARE(filter.applyFilter(&image, 1.0), false);

    QCOMPARE(image.pixelColor(0, 0), QColor(Qt::red));

    QVERIFY(filter.applyFilter(&image, 2.0));

    // NOTE: The radius is the tolerance.
    image = getImage(40);

    QCOMPARE(filter.applyFilter(&image, 1.0), true);

    image = getImage(41);

    QCOMPARE(filter.applyFilter(&image, 1.0), false);
}

void TestImageFilterMask::change()
{
    WImageFilterMask filter;

    filter.setFilterDelay(-1);

    QSignalSpy spy(&filter, SIGNAL(filterUpdated()));

    QImage image = getImage(32);

    filter.applyFilter(&image, 1.0);

    QCOMPARE(image.pixelColor(0, 0).alpha(), 0);

    // NOTE: The former mask is no longer used.
    filter.setRadius(0);

    QCOMPARE(spy.count(), 1);

    image = getImage(32);

    filter.applyFilter(&image, 1.0);

    QCOMPARE(image.pixelColor(0, 0), QColor(Qt::red));
}

void TestImageFilterMask::maxCache()
{
    WImageFilterMask filter;

    QSignalSpy spy(&filter, SIGNAL(maxCacheChanged()));

    for (int i = 0; i < 2; i++) filter.setMaxCache(2);

    QCOMPARE(filter.maxCache(), 2);

    QCOMPARE(spy.count(), 1);

    // NOTE: The filter still works when we go past the maximum.
    for (int i = 32; i < 37; i++)
    {
        QImage image = getImage(i);

        QVERIFY(filter.applyFilter(&image, 1.0));

        QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
    }

    filter.setMaxCache(0);

    QCOMPARE(filter.maxCache(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestImageFilterMask::benchFilter()
{
    WImageFilterMask filter;

    filter.setWidth (256);
    filter.setHeight(256);

    QImage image = getImage(256);

    QBENCHMARK
    {
        filter.applyFilter(&image, 1.0);
    }
}

W_TEST(TestImageFilterMask)

#include "TestImageFilterMask.moc"
