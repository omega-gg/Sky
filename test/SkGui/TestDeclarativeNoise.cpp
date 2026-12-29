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
#include <WDeclarativeNoise>

// Test includes
#include <Test.h>
#include "TestItem.h"

//-------------------------------------------------------------------------------------------------
// TestDeclarativeNoise
//-------------------------------------------------------------------------------------------------

class TestDeclarativeNoise : public QObject
{
    Q_OBJECT

private slots:
    void init   ();
    void cleanup();

    void create();

    void draw   ();
    void density();
    void animate();
    void visible();

    void fillMode();

    void texture();

    void benchTimer();

private: // Functions
    // NOTE: The number of pixels that the noise changes.
    int count(const QImage & image) const;

private: // Variables
    TestItem * _view;

    WDeclarativeNoise * _noise;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

int TestDeclarativeNoise::count(const QImage & image) const
{
    int result = 0;

    for (int y = 0; y < image.height(); y++)
    {
        for (int x = 0; x < image.width(); x++)
        {
            if (image.pixelColor(x, y) != QColor(Qt::white)) result++;
        }
    }

    return result;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativeNoise::init()
{
    _view = new TestItem;

    _noise = new WDeclarativeNoise;

    // NOTE: The noise doesn't move.
    _noise->setIncrement(0);

    _noise->setFillMode(WDeclarativeNoise::Stretch);

    _noise->setColor(Qt::black);

    _view->add(_noise);
}

void TestDeclarativeNoise::cleanup()
{
    delete _noise;
    delete _view;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeNoise::create()
{
    WDeclarativeNoise noise;

    QCOMPARE(noise.density  (), QSize(64, 36));
    QCOMPARE(noise.interval (), 16);
    QCOMPARE(noise.increment(), 20);
    QCOMPARE(noise.color    (), QColor(Qt::white));
    QCOMPARE(noise.smooth   (), false);

    QSignalSpy spyDensity  (&noise, SIGNAL(densityChanged  ()));
    QSignalSpy spyInterval (&noise, SIGNAL(intervalChanged ()));
    QSignalSpy spyIncrement(&noise, SIGNAL(incrementChanged()));
    QSignalSpy spyColor    (&noise, SIGNAL(colorChanged    ()));

    for (int i = 0; i < 2; i++)
    {
        noise.setDensity  (QSize(4, 4));
        noise.setInterval (5);
        noise.setIncrement(10);
        noise.setColor    (Qt::red);
    }

    QCOMPARE(noise.density  (), QSize(4, 4));
    QCOMPARE(noise.interval (), 5);
    QCOMPARE(noise.increment(), 10);
    QCOMPARE(noise.color    (), QColor(Qt::red));

    QCOMPARE(spyDensity  .count(), 1);
    QCOMPARE(spyInterval .count(), 1);
    QCOMPARE(spyIncrement.count(), 1);
    QCOMPARE(spyColor    .count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeNoise::draw()
{
    QCOMPARE(count(_view->grabWindow()), 0);

    _noise->componentComplete();

    // NOTE: The noise is random, but it can't leave most of the view white.
    QVERIFY(count(_view->grabWindow()) > 128);
}

void TestDeclarativeNoise::density()
{
    _noise->componentComplete();

    _noise->setDensity(QSize(1, 1));

    QImage image = _view->grabWindow();

    // NOTE: A single color fills the view.
    for (int i = 0; i < 16; i++) QCOMPARE(image.pixelColor(i, i), image.pixelColor(0, 0));
}

void TestDeclarativeNoise::animate()
{
    _noise->componentComplete();

    QImage image = _view->grabWindow();

    QTest::qWait(30);

    QCOMPARE(_view->grabWindow(), image);

    _noise->setIncrement(20);
    _noise->setInterval (1);

    QTRY_VERIFY(_view->grabWindow() != image);

    _noise->setIncrement(0);

    image = _view->grabWindow();

    QTest::qWait(30);

    QCOMPARE(_view->grabWindow(), image);
}

void TestDeclarativeNoise::visible()
{
    _noise->setInterval (1);
    _noise->setIncrement(20);

    _noise->componentComplete();

    QImage image = _view->grabWindow();

    QTRY_VERIFY(_view->grabWindow() != image);

    _noise->setVisible(false);

    QCOMPARE(count(_view->grabWindow()), 0);

    _noise->setVisible(true);

    image = _view->grabWindow();

    QTRY_VERIFY(_view->grabWindow() != image);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeNoise::fillMode()
{
    _noise->componentComplete();

    QSignalSpy spy(_noise, SIGNAL(fillModeChanged()));

    for (int i = 0; i < 2; i++) _noise->setFillMode(WDeclarativeNoise::PreserveAspectCrop);

    QCOMPARE(_noise->fillMode(), WDeclarativeNoise::PreserveAspectCrop);

    QCOMPARE(spy.count(), 1);

    // NOTE: The noise covers the view for each ratio.
    foreach (const QSize & size, QList<QSize>() << QSize(8, 4) << QSize(4, 8) << QSize(4, 4)
                                                << QSize(16, 16))
    {
        _noise->setDensity(size);

        QVERIFY(count(_view->grabWindow()) > 128);
    }
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeNoise::texture()
{
    _noise->componentComplete();

    _view->grabWindow();

    QSignalSpy spy(_noise, SIGNAL(mipmapChanged()));

    // NOTE: We go through each update of the texture.
    for (int i = 0; i < 2; i++) _noise->setMipmap(true);

    QVERIFY(_noise->mipmap());

    QCOMPARE(spy.count(), 1);

    _view->grabWindow();

    _noise->setMipmap(false);

    _noise->setSize(QSizeF(8, 8));

    _view->grabWindow();

    _noise->setMipmap(true);
    _noise->setSmooth(true);

    _noise->setDensity(QSize(4, 4));

    QImage image = _view->grabWindow();

    QCOMPARE(image.pixelColor(12, 12), QColor(Qt::white));

    // NOTE: An empty item removes the texture.
    _noise->setSize(QSizeF());

    QCOMPARE(count(_view->grabWindow()), 0);

    _noise->setSize(QSizeF(16, 16));

    QVERIFY(count(_view->grabWindow()) > 0);
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativeNoise::benchTimer()
{
    _noise->setIncrement(20);

    _noise->componentComplete();

    QTimerEvent event(0);

    QBENCHMARK
    {
        QCoreApplication::sendEvent(_noise, &event);
    }
}

W_TEST(TestDeclarativeNoise)

#include "TestDeclarativeNoise.moc"
