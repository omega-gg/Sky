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
#include <WImageFilterColor>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestImageFilterColor
//-------------------------------------------------------------------------------------------------

class TestImageFilterColor : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void color ();
    void format();

    void gradient_data();
    void gradient     ();

    void gradientStops ();
    void gradientUpdate();

    void benchFilter();

private: // Functions
    void addStop(WDeclarativeGradient * gradient, qreal position, const QColor & color);

private: // Variables
    QImage _image;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestImageFilterColor::addStop(WDeclarativeGradient * gradient, qreal          position,
                                                                    const QColor & color)
{
    WDeclarativeGradientStop * stop = new WDeclarativeGradientStop(gradient);

    stop->setPosition(position);
    stop->setColor   (color);

    QQmlListProperty<WDeclarativeGradientStop> stops = gradient->stops();

    stops.append(&stops, stop);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestImageFilterColor::init()
{
    // NOTE: A white square with a transparent margin.
    _image = QImage(6, 6, QImage::Format_ARGB32);

    _image.fill(Qt::transparent);

    for (int y = 1; y < 5; y++)
    {
        for (int x = 1; x < 5; x++) _image.setPixelColor(x, y, Qt::white);
    }
}

//-------------------------------------------------------------------------------------------------

void TestImageFilterColor::color()
{
    WImageFilterColor filter;

    QSignalSpy spy(&filter, SIGNAL(colorChanged()));

    for (int i = 0; i < 2; i++) filter.setColor(Qt::red);

    QCOMPARE(filter.color(), QColor(Qt::red));

    QCOMPARE(spy.count(), 1);

    _image.setPixelColor(2, 2, QColor(0, 0, 255, 128));

    QVERIFY(filter.applyFilter(&_image, 1.0));

    QCOMPARE(_image.pixelColor(1, 1), QColor(Qt::red));
    QCOMPARE(_image.pixelColor(4, 4), QColor(Qt::red));

    // NOTE: The alpha stays the same.
    QCOMPARE(_image.pixelColor(2, 2), QColor(255, 0, 0, 128));

    QCOMPARE(_image.pixelColor(0, 0).alpha(), 0);
    QCOMPARE(_image.pixelColor(5, 5).alpha(), 0);
}

void TestImageFilterColor::format()
{
    WImageFilterColor filter;

    filter.setColor(Qt::red);

    QImage image = _image.convertToFormat(QImage::Format_RGB888);

    QCOMPARE(filter.applyFilter(&image, 1.0), false);

    image = QImage(2, 2, QImage::Format_RGB32);

    image.fill(Qt::black);

    QVERIFY(filter.applyFilter(&image, 1.0));

    QCOMPARE(image.pixelColor(0, 0), QColor(Qt::red));

    image = QImage(2, 2, QImage::Format_ARGB32_Premultiplied);

    image.fill(Qt::transparent);

    QVERIFY(filter.applyFilter(&image, 1.0));

    QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
}

//-------------------------------------------------------------------------------------------------

void TestImageFilterColor::gradient_data()
{
    QTest::addColumn<int>("type");

    QTest::newRow("vertical")   << (int) WDeclarativeGradient::LinearVertical;
    QTest::newRow("horizontal") << (int) WDeclarativeGradient::LinearHorizontal;
}

void TestImageFilterColor::gradient()
{
    QFETCH(int, type);

    WDeclarativeGradient gradient;

    gradient.setType(static_cast<WDeclarativeGradient::GradientType> (type));

    addStop(&gradient, 0.0, Qt::red);

    WImageFilterColor filter;

    filter.setColor   (Qt::green);
    filter.setGradient(&gradient);

    QImage image = _image;

    // NOTE: We need two stops, otherwise we use the color.
    QVERIFY(filter.applyFilter(&image, 1.0));

    QCOMPARE(image.pixelColor(1, 1), QColor(Qt::green));

    addStop(&gradient, 1.0, Qt::blue);

    // NOTE: Changing a stop updates the gradient.
    gradient.getStops().first()->setColor(Qt::red);

    image = _image;

    QVERIFY(filter.applyFilter(&image, 1.0));

    // NOTE: The gradient starts after the margin.
    for (int i = 0; i < 4; i++)
    {
        QColor color(255 - (255 * i) / 4.0, 0, (255 * i) / 4.0);

        for (int j = 1; j < 5; j++)
        {
            if (type == WDeclarativeGradient::LinearVertical)
            {
                 QCOMPARE(image.pixelColor(j, i + 1), color);
            }
            else QCOMPARE(image.pixelColor(i + 1, j), color);
        }
    }

    QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
}

//-------------------------------------------------------------------------------------------------

void TestImageFilterColor::gradientStops()
{
    WDeclarativeGradient gradient;

    QVERIFY(gradient.gradient() == NULL);

    addStop(&gradient, 0.0, Qt::red);
    addStop(&gradient, 0.5, Qt::green);
    addStop(&gradient, 1.0, Qt::blue);

    QCOMPARE(gradient.getStops().count(), 3);

    QCOMPARE(gradient.getStops().at(1)->position(), 0.5);
    QCOMPARE(gradient.getStops().at(1)->color   (), QColor(Qt::green));

    QCOMPARE(gradient.gradient()->stops().count(), 3);

    QCOMPARE(gradient.gradient(), gradient.gradient());

    WImageFilterColor filter;

    filter.setGradient(&gradient);

    QVERIFY(filter.applyFilter(&_image, 1.0));

    QCOMPARE(_image.pixelColor(1, 1), QColor(Qt::red));
    QCOMPARE(_image.pixelColor(1, 3), QColor(Qt::green));
}

void TestImageFilterColor::gradientUpdate()
{
    WDeclarativeGradient gradientA;
    WDeclarativeGradient gradientB;

    addStop(&gradientA, 0.0, Qt::red);

    WImageFilterColor filter;

    filter.setFilterDelay(-1);

    QSignalSpy spyGradient(&filter, SIGNAL(gradientChanged()));
    QSignalSpy spyFilter  (&filter, SIGNAL(filterUpdated  ()));

    for (int i = 0; i < 2; i++) filter.setGradient(&gradientA);

    QCOMPARE(filter.gradient(), &gradientA);

    QCOMPARE(spyGradient.count(), 1);
    QCOMPARE(spyFilter  .count(), 1);

    gradientA.getStops().first()->setPosition(0.5);

    QCOMPARE(spyFilter.count(), 2);

    QSignalSpy spyType(&gradientA, SIGNAL(typeChanged()));

    for (int i = 0; i < 2; i++) gradientA.setType(WDeclarativeGradient::LinearHorizontal);

    QCOMPARE(spyType  .count(), 1);
    QCOMPARE(spyFilter.count(), 3);

    // NOTE: The filter stops following the former gradient.
    filter.setGradient(&gradientB);

    gradientA.setType(WDeclarativeGradient::LinearVertical);

    QCOMPARE(spyFilter.count(), 4);

    filter.setGradient(NULL);

    QVERIFY(filter.gradient() == NULL);
}

//-------------------------------------------------------------------------------------------------

void TestImageFilterColor::benchFilter()
{
    WDeclarativeGradient gradient;

    addStop(&gradient, 0.0, Qt::red);
    addStop(&gradient, 1.0, Qt::blue);

    WImageFilterColor filter;

    filter.setGradient(&gradient);

    QImage image(256, 256, QImage::Format_ARGB32_Premultiplied);

    image.fill(Qt::white);

    QBENCHMARK
    {
        filter.applyFilter(&image, 1.0);
    }
}

W_TEST(TestImageFilterColor)

#include "TestImageFilterColor.moc"
