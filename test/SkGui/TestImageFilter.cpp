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
#include <WControllerView>
#include <WImageFilter>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestFilter
//-------------------------------------------------------------------------------------------------

class TestFilter : public WImageFilter
{
public:
    TestFilter()
    {
        ratio = 0.0;
    }

protected: // WImageFilter implementation
    /* virtual */ bool filter(QImage * image, qreal ratio)
    {
        this->ratio = ratio;

        image->fill(Qt::red);

        return true;
    }

public: // Variables
    qreal ratio;
};

//-------------------------------------------------------------------------------------------------
// TestImageFilter
//-------------------------------------------------------------------------------------------------

class TestImageFilter : public QObject
{
    Q_OBJECT

private slots:
    void applyImage ();
    void applyPixmap();

    void refresh();
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestImageFilter::applyImage()
{
    TestFilter filter;

    QImage image;

    QCOMPARE(filter.applyFilter(&image, 1.0), false);

    image = QImage(2, 2, QImage::Format_ARGB32);

    image.fill(Qt::blue);

    QVERIFY(filter.applyFilter(&image, 2.0));

    QCOMPARE(filter.ratio, 2.0);

    QCOMPARE(image.pixelColor(1, 1), QColor(Qt::red));
}

void TestImageFilter::applyPixmap()
{
    TestFilter filter;

    QPixmap pixmap;

    QCOMPARE(filter.applyFilter(&pixmap, 1.0), false);

    pixmap = QPixmap(2, 2);

    pixmap.fill(Qt::blue);

    QVERIFY(filter.applyFilter(&pixmap, 1.0));

    QCOMPARE(filter.ratio, 1.0);

    QCOMPARE(pixmap.toImage().pixelColor(1, 1), QColor(Qt::red));
}

//-------------------------------------------------------------------------------------------------

void TestImageFilter::refresh()
{
    TestFilter filter;

    QCOMPARE(filter.filterDelay(), wControllerView->filterDelay());

    QSignalSpy spyDelay (&filter, SIGNAL(filterDelayChanged()));
    QSignalSpy spyFilter(&filter, SIGNAL(filterUpdated     ()));

    for (int i = 0; i < 2; i++) filter.setFilterDelay(10);

    QCOMPARE(filter.filterDelay(), 10);

    QCOMPARE(spyDelay.count(), 1);

    // NOTE: Several changes give a single update.
    for (int i = 0; i < 2; i++) QMetaObject::invokeMethod(&filter, "refreshFilter");

    QCOMPARE(spyFilter.count(), 0);

    QVERIFY(spyFilter.wait());

    QCOMPARE(spyFilter.count(), 1);

    // NOTE: Without a delay we update right away.
    filter.setFilterDelay(-1);

    QMetaObject::invokeMethod(&filter, "refreshFilter");

    QCOMPARE(spyFilter.count(), 2);
}

W_TEST(TestImageFilter)

#include "TestImageFilter.moc"
